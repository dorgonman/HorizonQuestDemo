#if WITH_DEV_AUTOMATION_TESTS

#include "NeutralQuestHostFixture.h"
#include "NeutralQuestHandIn.h"

#include "Misc/AutomationTest.h"

namespace
{
constexpr EAutomationTestFlags HandInTestFlags =
    EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask;

void MakeFactsReady(FNeutralQuestHostFixture& Fixture)
{
    Fixture.Context->RecordInteraction();
    Fixture.Context->SetProviderState(true, true);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoHandInEligibilityTest,
    "Plugin.HorizonQuestDemo.HostHandIn.EligibilityNoEffects", HandInTestFlags)

bool FHorizonQuestDemoHandInEligibilityTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Fixture;
    TestTrue(TEXT("Parent activates the step"), Fixture.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> HandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Host binds the active step"),
        HandIn->Bind(Fixture.Manager.Get(), Fixture.Context.Get(), Fixture.StepInfo));
    const FGuid Token = HandIn->GetOperationToken();
    TestTrue(TEXT("Accepted step has a host operation token"), Token.IsValid());
    MakeFactsReady(Fixture);

    TestTrue(TEXT("First eligibility query succeeds"), HandIn->CanSubmit(Token));
    TestTrue(TEXT("Repeated eligibility query remains true"), HandIn->CanSubmit(Token));
    TestTrue(TEXT("Query leaves the quest in progress"), Fixture.Manager->IsQuestInProgress(Fixture.StepInfo));
    TestEqual(TEXT("Query does not issue a reward"), Fixture.Context->GetRewardCount(), 0);
    HandIn->Unbind();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoHandInCheckedRetryTest,
    "Plugin.HorizonQuestDemo.HostHandIn.CheckedCompletionAndRetry", HandInTestFlags)

bool FHorizonQuestDemoHandInCheckedRetryTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Fixture;
    TestTrue(TEXT("Parent activates the step"), Fixture.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> HandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Hand-in binds"), HandIn->Bind(Fixture.Manager.Get(), Fixture.Context.Get(), Fixture.StepInfo));
    const FGuid Token = HandIn->GetOperationToken();
    MakeFactsReady(Fixture);
    TestTrue(TEXT("Query is initially eligible"), HandIn->CanSubmit(Token));

    Fixture.Context->SetProviderState(true, false);
    TestFalse(TEXT("Checked completion rejects changed facts"), HandIn->Submit(Token));
    TestTrue(TEXT("Rejected hand-in remains in progress"), Fixture.Manager->IsQuestInProgress(Fixture.StepInfo));
    TestEqual(TEXT("Rejected hand-in issues no reward"), Fixture.Context->GetRewardCount(), 0);
    TestFalse(TEXT("Current false fact is not eligible"), HandIn->CanSubmit(Token));

    Fixture.Context->SetProviderState(true, true);
    TestTrue(TEXT("Same active operation may retry after checked rejection"), HandIn->CanSubmit(Token));
    TestTrue(TEXT("Checked completion succeeds after facts recover"), HandIn->Submit(Token));
    TestTrue(TEXT("Quest completed successfully"), Fixture.Manager->IsQuestSuccess(Fixture.StepInfo));
    TestEqual(TEXT("Successful hand-in grants one reward"), Fixture.Context->GetRewardCount(), 1);
    TestFalse(TEXT("Consumed token cannot submit again"), HandIn->Submit(Token));
    HandIn->Unbind();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoHandInReentrantTest,
    "Plugin.HorizonQuestDemo.HostHandIn.ReentrantAndDuplicate", HandInTestFlags)

bool FHorizonQuestDemoHandInReentrantTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Fixture;
    TestTrue(TEXT("Parent activates the step"), Fixture.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> HandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Hand-in binds"), HandIn->Bind(Fixture.Manager.Get(), Fixture.Context.Get(), Fixture.StepInfo));
    MakeFactsReady(Fixture);
    const FGuid Token = HandIn->GetOperationToken();
    int32 CompletionCallbacks = 0;
    int32 SuccessfulReentries = 0;
    Fixture.Manager->OnCompleteQuestEventNative.AddLambda(
        [&HandIn, &Token, &CompletionCallbacks, &SuccessfulReentries](const FHorizonQuestInfo& InInfo,
            TScriptInterface<IHorizonQuestContextInterface>, bool)
        {
            if (InInfo.QuestRowHandle.RowName == FNeutralQuestHostFixture::StepId)
            {
                ++CompletionCallbacks;
                SuccessfulReentries += HandIn->Submit(Token) ? 1 : 0;
            }
        });

    TestTrue(TEXT("Initial hand-in succeeds"), HandIn->Submit(Token));
    TestFalse(TEXT("Duplicate callback cannot submit"), HandIn->Submit(Token));
    TestEqual(TEXT("Step completion callback fires once"), CompletionCallbacks, 1);
    TestEqual(TEXT("Completion callback cannot reenter submission"), SuccessfulReentries, 0);
    TestEqual(TEXT("Only one reward is granted"), Fixture.Context->GetRewardCount(), 1);
    HandIn->Unbind();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoHandInCancellationTest,
    "Plugin.HorizonQuestDemo.HostHandIn.CancelExpiryDropReaccept", HandInTestFlags)

bool FHorizonQuestDemoHandInCancellationTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Cancelled;
    TestTrue(TEXT("Cancelled case activates"), Cancelled.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> CancelledHandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Cancelled case binds"),
        CancelledHandIn->Bind(Cancelled.Manager.Get(), Cancelled.Context.Get(), Cancelled.StepInfo));
    MakeFactsReady(Cancelled);
    const FGuid CancelledToken = CancelledHandIn->GetOperationToken();
    CancelledHandIn->CancelPendingHandIn();
    TestFalse(TEXT("Cancelled callback is ignored"), CancelledHandIn->Submit(CancelledToken));
    TestTrue(TEXT("Cancellation does not mutate quest state"), Cancelled.Manager->IsQuestInProgress(Cancelled.StepInfo));
    TestEqual(TEXT("Cancellation issues no reward"), Cancelled.Context->GetRewardCount(), 0);

    FNeutralQuestHostFixture Expired;
    TestTrue(TEXT("Expiry case activates"), Expired.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> ExpiredHandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Expiry case binds"),
        ExpiredHandIn->Bind(Expired.Manager.Get(), Expired.Context.Get(), Expired.StepInfo));
    MakeFactsReady(Expired);
    const FGuid ExpiredToken = ExpiredHandIn->GetOperationToken();
    ExpiredHandIn->ExpirePendingHandIn();
    TestFalse(TEXT("Expired callback is ignored"), ExpiredHandIn->Submit(ExpiredToken));
    TestEqual(TEXT("Expiry issues no reward"), Expired.Context->GetRewardCount(), 0);

    FNeutralQuestHostFixture Reaccepted;
    TestTrue(TEXT("Reaccept case activates"), Reaccepted.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> ReacceptedHandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Reaccept case binds"),
        ReacceptedHandIn->Bind(Reaccepted.Manager.Get(), Reaccepted.Context.Get(), Reaccepted.StepInfo));
    MakeFactsReady(Reaccepted);
    const FGuid OldToken = ReacceptedHandIn->GetOperationToken();
    const FHorizonQuestInfo RowOnlyStep(FNeutralQuestHostFixture::StepId);
    Reaccepted.Manager->DropQuest(RowOnlyStep);
    TestFalse(TEXT("Row-only drop invalidates the old callback"), ReacceptedHandIn->Submit(OldToken));
    TestTrue(TEXT("Same row may be accepted again with row-only info"),
        Reaccepted.Manager->AcceptQuest(RowOnlyStep, Reaccepted.QuestContext(), false));
    const FGuid NewToken = ReacceptedHandIn->GetOperationToken();
    TestTrue(TEXT("Reaccept creates a distinct operation"), NewToken.IsValid() && NewToken != OldToken);
    TestFalse(TEXT("Old callback cannot complete the new operation"), ReacceptedHandIn->Submit(OldToken));
    TestTrue(TEXT("New operation can complete"), ReacceptedHandIn->Submit(NewToken));
    TestEqual(TEXT("New operation grants one reward"), Reaccepted.Context->GetRewardCount(), 1);
    CancelledHandIn->Unbind();
    ExpiredHandIn->Unbind();
    ReacceptedHandIn->Unbind();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoHandInRestoreTest,
    "Plugin.HorizonQuestDemo.HostHandIn.ArchiveRestore", HandInTestFlags)

bool FHorizonQuestDemoHandInRestoreTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Source;
    TestTrue(TEXT("Source activates"), Source.Activate());
    FHorizonQuestArchiveData InProgressArchive;
    Source.Manager->GetArchiveData(InProgressArchive);
    TStrongObjectPtr<UHorizonQuestDemoHandIn> SourceHandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Source hand-in binds"), SourceHandIn->Bind(Source.Manager.Get(), Source.Context.Get(), Source.StepInfo));
    MakeFactsReady(Source);
    TestTrue(TEXT("Source completes"), SourceHandIn->Submit(SourceHandIn->GetOperationToken()));
    FHorizonQuestArchiveData CompletedArchive;
    Source.Manager->GetArchiveData(CompletedArchive);

    FNeutralQuestHostFixture Restored;
    TestTrue(TEXT("Target activates before restore"), Restored.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> RestoredHandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Target hand-in binds"),
        RestoredHandIn->Bind(Restored.Manager.Get(), Restored.Context.Get(), Restored.StepInfo));
    const FGuid PreRestoreToken = RestoredHandIn->GetOperationToken();
    int32 CompletionCallbacks = 0;
    Restored.Manager->OnCompleteQuestEventNative.AddLambda(
        [&CompletionCallbacks](const FHorizonQuestInfo& InInfo,
            TScriptInterface<IHorizonQuestContextInterface>, bool)
        {
            if (InInfo.QuestRowHandle.RowName == FNeutralQuestHostFixture::StepId)
            {
                ++CompletionCallbacks;
            }
        });

    RestoredHandIn->RestoreArchive(CompletedArchive);
    TestTrue(TEXT("Completed whole-manager archive restores state"), Restored.Manager->IsQuestSuccess(Restored.StepInfo));
    TestFalse(TEXT("Pre-restore operation is stale"), RestoredHandIn->Submit(PreRestoreToken));
    TestFalse(TEXT("Completed restore has no pending hand-in"), RestoredHandIn->GetOperationToken().IsValid());
    TestEqual(TEXT("Restore does not replay completion"), CompletionCallbacks, 0);
    TestEqual(TEXT("Restore does not replay reward"), Restored.Context->GetRewardCount(), 0);

    RestoredHandIn->RestoreArchive(InProgressArchive);
    const FGuid ResumedToken = RestoredHandIn->GetOperationToken();
    TestTrue(TEXT("Restored in-progress step receives a new operation"),
        ResumedToken.IsValid() && ResumedToken != PreRestoreToken);
    TestFalse(TEXT("Old operation cannot complete restored step"), RestoredHandIn->Submit(PreRestoreToken));
    TestEqual(TEXT("Second restore still replays no reward"), Restored.Context->GetRewardCount(), 0);
    MakeFactsReady(Restored);
    TestTrue(TEXT("Fresh host action after restore can complete"), RestoredHandIn->Submit(ResumedToken));
    TestEqual(TEXT("Only new action grants a reward"), Restored.Context->GetRewardCount(), 1);
    TestEqual(TEXT("Only new action broadcasts completion"), CompletionCallbacks, 1);
    SourceHandIn->Unbind();
    RestoredHandIn->Unbind();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoHandInIsolationTest,
    "Plugin.HorizonQuestDemo.HostHandIn.SkipAndManagerIsolation", HandInTestFlags)

bool FHorizonQuestDemoHandInIsolationTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture First;
    FNeutralQuestHostFixture Second;
    TestTrue(TEXT("First parent activates"), First.Activate());
    TestTrue(TEXT("Second parent activates"), Second.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> FirstHandIn(NewObject<UHorizonQuestDemoHandIn>());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> SecondHandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("First hand-in binds"), FirstHandIn->Bind(First.Manager.Get(), First.Context.Get(), First.StepInfo));
    TestTrue(TEXT("Second hand-in binds"), SecondHandIn->Bind(Second.Manager.Get(), Second.Context.Get(), Second.StepInfo));
    MakeFactsReady(First);
    MakeFactsReady(Second);
    const FGuid FirstToken = FirstHandIn->GetOperationToken();
    const FGuid SecondToken = SecondHandIn->GetOperationToken();
    TestTrue(TEXT("Managers have distinct operation tokens"), FirstToken != SecondToken);

    int32 PresentationSkips = 0;
    FGuid SkippedToken;
    FirstHandIn->OnPresentationSkipped().AddLambda(
        [&PresentationSkips, &SkippedToken](const FGuid& InToken)
        {
            ++PresentationSkips;
            SkippedToken = InToken;
        });
    TestTrue(TEXT("Presentation may be skipped"), FirstHandIn->SkipPresentation(FirstToken));
    TestEqual(TEXT("Host presentation callback fires once"), PresentationSkips, 1);
    TestTrue(TEXT("Presentation callback receives current token"), SkippedToken == FirstToken);
    TestTrue(TEXT("Skip does not complete the quest"), First.Manager->IsQuestInProgress(First.StepInfo));
    TestEqual(TEXT("Skip grants no reward"), First.Context->GetRewardCount(), 0);
    TestFalse(TEXT("First token cannot submit to second manager"), SecondHandIn->Submit(FirstToken));
    TestFalse(TEXT("Second token cannot submit to first manager"), FirstHandIn->Submit(SecondToken));
    TestTrue(TEXT("First manager completes independently"), FirstHandIn->Submit(FirstToken));
    TestTrue(TEXT("Second manager remains in progress"), Second.Manager->IsQuestInProgress(Second.StepInfo));
    TestEqual(TEXT("Second context has no reward yet"), Second.Context->GetRewardCount(), 0);
    TestTrue(TEXT("Second manager completes with its token"), SecondHandIn->Submit(SecondToken));
    TestEqual(TEXT("First context receives one reward"), First.Context->GetRewardCount(), 1);
    TestEqual(TEXT("Second context receives one reward"), Second.Context->GetRewardCount(), 1);
    FirstHandIn->Unbind();
    SecondHandIn->Unbind();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoHandInRepeatTest,
    "Plugin.HorizonQuestDemo.HostHandIn.RepeatableNewOperation", HandInTestFlags)

bool FHorizonQuestDemoHandInRepeatTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Fixture;
    // Keep the parent active so the repeatable nested step may be accepted again.
    Fixture.StepGraph->SuperQuestRowName = NAME_None;
    TestTrue(TEXT("Parent activates the repeatable step"), Fixture.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> HandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Hand-in binds"), HandIn->Bind(Fixture.Manager.Get(), Fixture.Context.Get(), Fixture.StepInfo));
    MakeFactsReady(Fixture);
    const FGuid FirstToken = HandIn->GetOperationToken();
    TestTrue(TEXT("First operation completes"), HandIn->Submit(FirstToken));
    TestEqual(TEXT("First operation grants one reward"), Fixture.Context->GetRewardCount(), 1);

    TestTrue(TEXT("Completed repeatable step accepts a new round"),
        Fixture.Manager->AcceptQuest(Fixture.StepInfo, Fixture.QuestContext(), false));
    const FGuid SecondToken = HandIn->GetOperationToken();
    TestTrue(TEXT("New round has a distinct operation"), SecondToken.IsValid() && SecondToken != FirstToken);
    TestFalse(TEXT("First callback cannot complete second round"), HandIn->Submit(FirstToken));
    TestTrue(TEXT("Second round completes"), HandIn->Submit(SecondToken));
    TestEqual(TEXT("Each legitimate round grants one reward"), Fixture.Context->GetRewardCount(), 2);
    HandIn->Unbind();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoHandInCallbackOrderTest,
    "Plugin.HorizonQuestDemo.HostHandIn.ReacceptDuringCompletionCallback", HandInTestFlags)

bool FHorizonQuestDemoHandInCallbackOrderTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Fixture;
    Fixture.StepGraph->SuperQuestRowName = NAME_None;
    TestTrue(TEXT("Parent activates the repeatable step"), Fixture.Activate());

    // This listener intentionally registers before the hand-in observer.
    int32 ReacceptCount = 0;
    Fixture.Manager->OnCompleteQuestEventNative.AddLambda(
        [&Fixture, &ReacceptCount](const FHorizonQuestInfo& InInfo,
            TScriptInterface<IHorizonQuestContextInterface>, bool)
        {
            if (InInfo.QuestRowHandle.RowName == FNeutralQuestHostFixture::StepId && ReacceptCount == 0)
            {
                ReacceptCount += Fixture.Manager->AcceptQuest(Fixture.StepInfo, Fixture.QuestContext(), false) ? 1 : 0;
            }
        });

    TStrongObjectPtr<UHorizonQuestDemoHandIn> HandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Hand-in binds after the earlier completion listener"),
        HandIn->Bind(Fixture.Manager.Get(), Fixture.Context.Get(), Fixture.StepInfo));
    MakeFactsReady(Fixture);
    const FGuid FirstToken = HandIn->GetOperationToken();
    TestTrue(TEXT("First hand-in completes"), HandIn->Submit(FirstToken));
    TestEqual(TEXT("Earlier completion listener reaccepts once"), ReacceptCount, 1);
    TestTrue(TEXT("Reaccepted step is in progress"), Fixture.Manager->IsQuestInProgress(Fixture.StepInfo));
    const FGuid SecondToken = HandIn->GetOperationToken();
    TestTrue(TEXT("Later old-completion observer preserves new token"),
        SecondToken.IsValid() && SecondToken != FirstToken);
    TestFalse(TEXT("Old token cannot complete new round"), HandIn->Submit(FirstToken));
    TestTrue(TEXT("New token completes new round"), HandIn->Submit(SecondToken));
    TestEqual(TEXT("Each round rewards once"), Fixture.Context->GetRewardCount(), 2);
    HandIn->Unbind();
    return true;
}

#endif
