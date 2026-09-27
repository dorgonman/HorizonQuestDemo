#if WITH_DEV_AUTOMATION_TESTS

#include "NeutralQuestHostFixture.h"

#include "Misc/AutomationTest.h"

const FName FNeutralQuestHostFixture::ParentId(TEXT("NeutralParent"));
const FName FNeutralQuestHostFixture::StepId(TEXT("NeutralStep"));

namespace
{
constexpr EAutomationTestFlags NeutralQuestTestFlags =
    EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoEarlyInteractionTest,
    "Plugin.HorizonQuestDemo.HostConditions.PreActivationLatched", NeutralQuestTestFlags)

bool FHorizonQuestDemoEarlyInteractionTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Fixture;
    TStrongObjectPtr<UHorizonQuestDemoConditionObserver> Observer(
        NewObject<UHorizonQuestDemoConditionObserver>());
    TestTrue(TEXT("Host observes the inactive step"),
        Observer->Bind(Fixture.Manager.Get(), Fixture.Context.Get(), Fixture.StepInfo));
    Fixture.Context->RecordInteraction();
    Fixture.Context->SetProviderState(true, true);
    TestFalse(TEXT("Early facts do not make the inactive step eligible"), Observer->WasLastEligible());

    TestFalse(TEXT("Inactive step has no quest progress"), Fixture.Manager->IsQuestInProgress(Fixture.StepInfo));
    TestFalse(TEXT("Early fact cannot complete an inactive step"),
        Fixture.Manager->CompleteQuest(Fixture.StepInfo, Fixture.QuestContext(), true, false));
    TestEqual(TEXT("Early fact has no reward"), Fixture.Context->GetRewardCount(), 0);

    TestTrue(TEXT("Parent accepts"), Fixture.Activate());
    TestTrue(TEXT("Nested step is accepted after parent activation"),
        Fixture.Manager->IsQuestInProgress(Fixture.StepInfo));
    TestTrue(TEXT("Accept notification refreshes the bound observer"), Observer->WasLastEligible());
    TestTrue(TEXT("Recorded host fact is recognized after activation"),
        Fixture.Manager->IsQuestCompletable(Fixture.StepInfo, Fixture.QuestContext()));
    TestEqual(TEXT("Eligibility alone has no reward"), Fixture.Context->GetRewardCount(), 0);
    const int32 ReadsAfterActivation = Observer->GetReevaluationCount();
    TestFalse(TEXT("Repeated parent activation is rejected"), Fixture.Activate());
    TestEqual(TEXT("Repeated activation adds no observer reads"),
        Observer->GetReevaluationCount(), ReadsAfterActivation);
    TestEqual(TEXT("Repeated activation adds no reward"), Fixture.Context->GetRewardCount(), 0);
    Observer->Unbind();
    Fixture.Context->SetProviderState(true, false);
    TestEqual(TEXT("Teardown removes activation and fact subscriptions"),
        Observer->GetReevaluationCount(), ReadsAfterActivation);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoContinuousConditionTest,
    "Plugin.HorizonQuestDemo.HostConditions.ContinuousAndReadiness", NeutralQuestTestFlags)

bool FHorizonQuestDemoContinuousConditionTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Fixture;
    TestTrue(TEXT("Parent accepts"), Fixture.Activate());
    Fixture.Context->RecordInteraction();

    TStrongObjectPtr<UHorizonQuestDemoConditionObserver> Observer(
        NewObject<UHorizonQuestDemoConditionObserver>());
    TestTrue(TEXT("Host binds one condition observer"),
        Observer->Bind(Fixture.Manager.Get(), Fixture.Context.Get(), Fixture.StepInfo));
    TestFalse(TEXT("Unavailable provider is unsatisfied"), Observer->WasLastEligible());

    Fixture.Context->SetProviderState(false, true);
    TestFalse(TEXT("Unready true value is still unsatisfied"), Observer->WasLastEligible());
    Fixture.Context->SetProviderState(true, false);
    TestFalse(TEXT("Ready false value is unsatisfied"), Observer->WasLastEligible());
    Fixture.Context->SetProviderState(true, true);
    TestTrue(TEXT("Host-triggered reevaluation observes ready true"), Observer->WasLastEligible());
    Fixture.Context->SetProviderState(true, false);
    TestFalse(TEXT("Continuous condition can become false before completion"), Observer->WasLastEligible());
    Fixture.Context->SetProviderState(true, true);
    TestTrue(TEXT("Continuous condition can become true again"), Observer->WasLastEligible());

    const FHorizonQuestInfo RowOnlyStep(FNeutralQuestHostFixture::StepId);
    Fixture.Manager->DropQuest(RowOnlyStep);
    TestFalse(TEXT("Row-only drop refreshes the observer"), Observer->WasLastEligible());
    TestTrue(TEXT("Row-only step may be accepted again"),
        Fixture.Manager->AcceptQuest(RowOnlyStep, Fixture.QuestContext(), false));
    TestTrue(TEXT("Row-only acceptance refreshes the observer"), Observer->WasLastEligible());

    TestTrue(TEXT("Checked completion succeeds once"),
        Fixture.Manager->CompleteQuest(Fixture.StepInfo, Fixture.QuestContext(), true, false));
    TestEqual(TEXT("One concrete host reward"), Fixture.Context->GetRewardCount(), 1);
    Fixture.Context->SetProviderState(true, false);
    TestTrue(TEXT("Completed state is not rolled back by a later false value"),
        Fixture.Manager->IsQuestSuccess(Fixture.StepInfo));
    TestEqual(TEXT("Condition changes never replay rewards"), Fixture.Context->GetRewardCount(), 1);
    Observer->Unbind();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoRestoreObserverTest,
    "Plugin.HorizonQuestDemo.HostConditions.RestoreAndTeardown", NeutralQuestTestFlags)

bool FHorizonQuestDemoRestoreObserverTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Source;
    Source.Context->RecordInteraction();
    Source.Context->SetProviderState(true, true);
    TestTrue(TEXT("Source parent accepts"), Source.Activate());
    TestTrue(TEXT("Source step completes"),
        Source.Manager->CompleteQuest(Source.StepInfo, Source.QuestContext(), true, false));
    TestEqual(TEXT("Source reward executed once"), Source.Context->GetRewardCount(), 1);

    FHorizonQuestArchiveData Archive;
    Source.Manager->GetArchiveData(Archive);

    FNeutralQuestHostFixture Restored;
    int32 CompletionCallbacks = 0;
    Restored.Manager->OnCompleteQuestEventNative.AddLambda(
        [&CompletionCallbacks](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>, bool)
        {
            ++CompletionCallbacks;
        });
    Restored.Manager->SetArchiveData(Archive);
    Restored.Manager->SetArchiveData(Archive);
    TestTrue(TEXT("Whole-manager archive restores completed state"),
        Restored.Manager->IsQuestSuccess(Restored.StepInfo));
    TestEqual(TEXT("Restore emits no completion callback"), CompletionCallbacks, 0);
    TestEqual(TEXT("Restore does not replay host reward"), Restored.Context->GetRewardCount(), 0);

    TStrongObjectPtr<UHorizonQuestDemoConditionObserver> Observer(
        NewObject<UHorizonQuestDemoConditionObserver>());
    TestTrue(TEXT("Observer binds after restore"),
        Observer->Bind(Restored.Manager.Get(), Restored.Context.Get(), Restored.StepInfo));
    const int32 FirstReadCount = Observer->GetReevaluationCount();
    TestTrue(TEXT("Repeated bind remains valid"),
        Observer->Bind(Restored.Manager.Get(), Restored.Context.Get(), Restored.StepInfo));
    TestEqual(TEXT("Repeated bind does not duplicate initial read"),
        Observer->GetReevaluationCount(), FirstReadCount);
    Restored.Context->SetProviderState(true, true);
    TestEqual(TEXT("One host fact change causes one reevaluation"),
        Observer->GetReevaluationCount(), FirstReadCount + 1);
    Observer->Unbind();
    Restored.Context->SetProviderState(true, false);
    TestEqual(TEXT("Teardown removes the subscription"),
        Observer->GetReevaluationCount(), FirstReadCount + 1);
    TestEqual(TEXT("Rebinding and teardown cannot replay reward"), Restored.Context->GetRewardCount(), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoConditionIsolationTest,
    "Plugin.HorizonQuestDemo.HostConditions.ManagerContextIsolation", NeutralQuestTestFlags)

bool FHorizonQuestDemoConditionIsolationTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture First;
    FNeutralQuestHostFixture Second;
    TestTrue(TEXT("First parent accepts"), First.Activate());
    TestTrue(TEXT("Second parent accepts"), Second.Activate());
    First.Context->RecordInteraction();
    First.Context->SetProviderState(true, true);
    Second.Context->SetProviderState(true, true);

    TestTrue(TEXT("First context is eligible"),
        First.Manager->IsQuestCompletable(First.StepInfo, First.QuestContext()));
    TestFalse(TEXT("Second context does not inherit the first latched fact"),
        Second.Manager->IsQuestCompletable(Second.StepInfo, Second.QuestContext()));
    Second.Context->RecordInteraction();
    TestTrue(TEXT("Second context can become eligible independently"),
        Second.Manager->IsQuestCompletable(Second.StepInfo, Second.QuestContext()));
    First.Context->SetProviderState(true, false);
    TestFalse(TEXT("First current value changes independently"),
        First.Manager->IsQuestCompletable(First.StepInfo, First.QuestContext()));
    TestTrue(TEXT("Second manager remains eligible"),
        Second.Manager->IsQuestCompletable(Second.StepInfo, Second.QuestContext()));
    TestEqual(TEXT("Neither eligibility query issued a reward"),
        First.Context->GetRewardCount() + Second.Context->GetRewardCount(), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoRestoreInProgressTest,
    "Plugin.HorizonQuestDemo.HostConditions.RestoreInProgressEligibility", NeutralQuestTestFlags)

bool FHorizonQuestDemoRestoreInProgressTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Source;
    TestTrue(TEXT("Source parent accepts"), Source.Activate());
    FHorizonQuestArchiveData Archive;
    Source.Manager->GetArchiveData(Archive);

    FNeutralQuestHostFixture Restored;
    Restored.Context->RecordInteraction();
    Restored.Context->SetProviderState(true, true);
    TStrongObjectPtr<UHorizonQuestDemoConditionObserver> Observer(
        NewObject<UHorizonQuestDemoConditionObserver>());
    TestTrue(TEXT("Host binds before archive restore"),
        Observer->Bind(Restored.Manager.Get(), Restored.Context.Get(), Restored.StepInfo));
    TestFalse(TEXT("Step is not eligible before restore"), Observer->WasLastEligible());

    int32 CompletionCallbacks = 0;
    Restored.Manager->OnCompleteQuestEventNative.AddLambda(
        [&CompletionCallbacks](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>, bool)
        {
            ++CompletionCallbacks;
        });
    Restored.Manager->SetArchiveData(Archive);
    TestTrue(TEXT("Host refresh after restore sees an in-progress eligible step"),
        Observer->RefreshAfterRestore());
    Restored.Manager->SetArchiveData(Archive);
    TestTrue(TEXT("Repeated restore remains eligible after host refresh"),
        Observer->RefreshAfterRestore());
    TestEqual(TEXT("Archive restore fires no completion callback"), CompletionCallbacks, 0);
    TestEqual(TEXT("Archive restore fires no reward"), Restored.Context->GetRewardCount(), 0);
    Observer->Unbind();
    return true;
}

#endif
