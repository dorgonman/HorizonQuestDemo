#if WITH_DEV_AUTOMATION_TESTS

#include "NeutralQuestHostFixture.h"
#include "NeutralQuestHandIn.h"

#include "Misc/AutomationTest.h"
#include "Serialization/HorizonQuestArchive.h"

namespace
{
constexpr EAutomationTestFlags ArchiveTestFlags =
    EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask;

const FName SiblingId(TEXT("ArchiveSibling"));

FHorizonQuestInfo AddSibling(FNeutralQuestHostFixture& Fixture)
{
    Fixture.Table->AddRow(SiblingId, FHorizonQuestTableRow());

    auto* SiblingNode = NewObject<UHorizonQuestGraphNode>(Fixture.StepGraph.Get());
    SiblingNode->Graph = Fixture.StepGraph.Get();
    SiblingNode->QuestRowName = SiblingId;
    Fixture.StepGraph->AddGraphNode(SiblingNode);

    FHorizonQuestInfo SiblingInfo(SiblingId);
    SiblingInfo.QuestRowHandle.DataTable = Fixture.Table.Get();
    return SiblingInfo;
}

void MakeFactsReady(FNeutralQuestHostFixture& Fixture)
{
    Fixture.Context->RecordInteraction();
    Fixture.Context->SetProviderState(true, true);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoArchiveMixedRowsTest,
    "Plugin.HorizonQuestDemo.HostArchive.MixedRowsHistoryAndTimes", ArchiveTestFlags)

bool FHorizonQuestDemoArchiveMixedRowsTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Fixture;
    const FHorizonQuestInfo SiblingInfo = AddSibling(Fixture);
    MakeFactsReady(Fixture);
    TestTrue(TEXT("Parent accepts both child rows"), Fixture.Activate());
    TestTrue(TEXT("Parent remains in progress"), Fixture.Manager->IsQuestInProgress(Fixture.ParentInfo));
    TestTrue(TEXT("Repeatable row begins in progress"), Fixture.Manager->IsQuestInProgress(Fixture.StepInfo));
    TestTrue(TEXT("Sibling begins in progress"), Fixture.Manager->IsQuestInProgress(SiblingInfo));

    TestTrue(TEXT("First checked completion succeeds"),
        Fixture.Manager->CompleteQuest(Fixture.StepInfo, Fixture.QuestContext(), true, false));
    TestTrue(TEXT("Repeatable row accepts a second round"),
        Fixture.Manager->AcceptQuest(Fixture.StepInfo, Fixture.QuestContext(), false));
    TestTrue(TEXT("Second checked completion succeeds"),
        Fixture.Manager->CompleteQuest(Fixture.StepInfo, Fixture.QuestContext(), true, false));
    TestEqual(TEXT("Two completed rounds grant two external rewards"), Fixture.Context->GetRewardCount(), 2);

    const auto* SavedParentData = Fixture.Manager->GetQuestData(Fixture.ParentInfo);
    const auto* SavedStepData = Fixture.Manager->GetQuestData(Fixture.StepInfo);
    const auto* SavedSiblingData = Fixture.Manager->GetQuestData(SiblingInfo);
    if (!TestNotNull(TEXT("Parent data exists at snapshot"), SavedParentData) ||
        !TestNotNull(TEXT("Repeatable data exists at snapshot"), SavedStepData) ||
        !TestNotNull(TEXT("Sibling data exists at snapshot"), SavedSiblingData))
    {
        return false;
    }
    const FHorizonQuestGraphNodeData SavedParent = *SavedParentData;
    const FHorizonQuestGraphNodeData SavedStep = *SavedStepData;
    const FHorizonQuestGraphNodeData SavedSibling = *SavedSiblingData;
    TestEqual(TEXT("Snapshot records two successful rounds"), SavedStep.SuccessCount, 2);
    TestTrue(TEXT("Snapshot contains an accepted time"), SavedStep.AcceptedTime != FDateTime(0));
    TestTrue(TEXT("Snapshot contains a completed time"), SavedStep.CompletedTime != FDateTime(0));

    FHorizonQuestArchiveData Archive;
    Fixture.Manager->GetArchiveData(Archive);
    if (!TestTrue(TEXT("Whole-manager snapshot has serialized bytes"), !Archive.Data.IsEmpty()))
    {
        return false;
    }

    TestTrue(TEXT("Third round accepts after snapshot"),
        Fixture.Manager->AcceptQuest(Fixture.StepInfo, Fixture.QuestContext(), false));
    TestTrue(TEXT("Third round completes after snapshot"),
        Fixture.Manager->CompleteQuest(Fixture.StepInfo, Fixture.QuestContext(), true, false));
    TestTrue(TEXT("Sibling completes after snapshot"),
        Fixture.Manager->CompleteQuest(SiblingInfo, Fixture.QuestContext(), true, false));
    TestTrue(TEXT("Both children complete the parent after snapshot"),
        Fixture.Manager->IsQuestSuccess(Fixture.ParentInfo));
    TestEqual(TEXT("Post-snapshot reward remains external"), Fixture.Context->GetRewardCount(), 3);

    int32 AcceptCallbacks = 0;
    int32 CompleteCallbacks = 0;
    int32 StateCallbacks = 0;
    const FDelegateHandle AcceptHandle = Fixture.Manager->OnAcceptQuestEventNative.AddLambda(
        [&AcceptCallbacks](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>)
        {
            ++AcceptCallbacks;
        });
    const FDelegateHandle CompleteHandle = Fixture.Manager->OnCompleteQuestEventNative.AddLambda(
        [&CompleteCallbacks](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>, bool)
        {
            ++CompleteCallbacks;
        });
    const FDelegateHandle StateHandle = Fixture.Manager->OnQuestStateChangedEventNative.AddLambda(
        [&StateCallbacks](const FHorizonQuestGraphNodeData&, EHorizonQuestState, EHorizonQuestState)
        {
            ++StateCallbacks;
        });

    Fixture.Manager->SetArchiveData(Archive);
    const auto* RestoredParent = Fixture.Manager->GetQuestData(Fixture.ParentInfo);
    const auto* RestoredStep = Fixture.Manager->GetQuestData(Fixture.StepInfo);
    const auto* RestoredSibling = Fixture.Manager->GetQuestData(SiblingInfo);
    if (!TestNotNull(TEXT("Parent data survives restore"), RestoredParent) ||
        !TestNotNull(TEXT("Repeatable data survives restore"), RestoredStep) ||
        !TestNotNull(TEXT("Sibling data survives restore"), RestoredSibling))
    {
        Fixture.Manager->OnAcceptQuestEventNative.Remove(AcceptHandle);
        Fixture.Manager->OnCompleteQuestEventNative.Remove(CompleteHandle);
        Fixture.Manager->OnQuestStateChangedEventNative.Remove(StateHandle);
        return false;
    }
    TestEqual(TEXT("Parent state returns to snapshot"), RestoredParent->QuestState, SavedParent.QuestState);
    TestEqual(TEXT("Repeatable state returns to snapshot"), RestoredStep->QuestState, SavedStep.QuestState);
    TestEqual(TEXT("Sibling state returns to snapshot"), RestoredSibling->QuestState, SavedSibling.QuestState);
    TestEqual(TEXT("Repeat history returns to snapshot"), RestoredStep->SuccessCount, SavedStep.SuccessCount);
    TestEqual(TEXT("Failed history returns to snapshot"), RestoredStep->FailedCount, SavedStep.FailedCount);
    TestEqual(TEXT("Sibling completion count returns to snapshot"),
        RestoredSibling->SuccessCount, SavedSibling.SuccessCount);
    TestEqual(TEXT("Parent completion count returns to snapshot"),
        RestoredParent->SuccessCount, SavedParent.SuccessCount);
    TestEqual(TEXT("Repeatable accepted time round-trips exactly"),
        RestoredStep->AcceptedTime, SavedStep.AcceptedTime);
    TestEqual(TEXT("Repeatable completed time round-trips exactly"),
        RestoredStep->CompletedTime, SavedStep.CompletedTime);
    TestEqual(TEXT("Sibling accepted time round-trips exactly"),
        RestoredSibling->AcceptedTime, SavedSibling.AcceptedTime);
    TestEqual(TEXT("Sibling incomplete time round-trips exactly"),
        RestoredSibling->CompletedTime, SavedSibling.CompletedTime);
    TestEqual(TEXT("Parent accepted time round-trips exactly"),
        RestoredParent->AcceptedTime, SavedParent.AcceptedTime);
    TestEqual(TEXT("Parent incomplete time round-trips exactly"),
        RestoredParent->CompletedTime, SavedParent.CompletedTime);
    TestTrue(TEXT("Parent is in progress again"), Fixture.Manager->IsQuestInProgress(Fixture.ParentInfo));
    TestTrue(TEXT("Sibling is in progress again"), Fixture.Manager->IsQuestInProgress(SiblingInfo));
    TestEqual(TEXT("Restore does not roll back external rewards"), Fixture.Context->GetRewardCount(), 3);

    Fixture.Manager->SetArchiveData(Archive);
    TestEqual(TEXT("Repeated restore emits no accept callback"), AcceptCallbacks, 0);
    TestEqual(TEXT("Repeated restore emits no complete callback"), CompleteCallbacks, 0);
    TestEqual(TEXT("Repeated restore emits no state transition callback"), StateCallbacks, 0);
    TestEqual(TEXT("Repeated restore grants no reward"), Fixture.Context->GetRewardCount(), 3);
    Fixture.Manager->OnAcceptQuestEventNative.Remove(AcceptHandle);
    Fixture.Manager->OnCompleteQuestEventNative.Remove(CompleteHandle);
    Fixture.Manager->OnQuestStateChangedEventNative.Remove(StateHandle);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoArchiveManagerIsolationTest,
    "Plugin.HorizonQuestDemo.HostArchive.ManagerIsolationAndRefresh", ArchiveTestFlags)

bool FHorizonQuestDemoArchiveManagerIsolationTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture First;
    FNeutralQuestHostFixture Second;
    MakeFactsReady(First);
    MakeFactsReady(Second);
    TestTrue(TEXT("First manager activates"), First.Activate());
    TestTrue(TEXT("Second manager activates"), Second.Activate());
    FHorizonQuestArchiveData FirstArchive;
    First.Manager->GetArchiveData(FirstArchive);
    if (!TestTrue(TEXT("First manager has a valid snapshot"), !FirstArchive.Data.IsEmpty()))
    {
        return false;
    }

    TStrongObjectPtr<UHorizonQuestDemoConditionObserver> Observer(
        NewObject<UHorizonQuestDemoConditionObserver>());
    TestTrue(TEXT("Host observer binds before state mutation"),
        Observer->Bind(First.Manager.Get(), First.Context.Get(), First.StepInfo));
    TestTrue(TEXT("First manager is initially eligible"), Observer->WasLastEligible());
    TestTrue(TEXT("First manager completes after snapshot"),
        First.Manager->CompleteQuest(First.StepInfo, First.QuestContext(), true, false));
    TestFalse(TEXT("Observer sees completion"), Observer->WasLastEligible());
    TestTrue(TEXT("Second manager completes independently"),
        Second.Manager->CompleteQuest(Second.StepInfo, Second.QuestContext(), true, false));
    const auto* SecondData = Second.Manager->GetQuestData(Second.StepInfo);
    if (!TestNotNull(TEXT("Second manager has completed data"), SecondData))
    {
        Observer->Unbind();
        return false;
    }
    const FHorizonQuestGraphNodeData SecondBefore = *SecondData;
    const int32 ReadsBeforeRestore = Observer->GetReevaluationCount();

    int32 FirstAcceptCallbacks = 0;
    int32 FirstCompleteCallbacks = 0;
    int32 SecondCompleteCallbacks = 0;
    const FDelegateHandle FirstAcceptHandle = First.Manager->OnAcceptQuestEventNative.AddLambda(
        [&FirstAcceptCallbacks](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>)
        {
            ++FirstAcceptCallbacks;
        });
    const FDelegateHandle FirstCompleteHandle = First.Manager->OnCompleteQuestEventNative.AddLambda(
        [&FirstCompleteCallbacks](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>, bool)
        {
            ++FirstCompleteCallbacks;
        });
    const FDelegateHandle SecondCompleteHandle = Second.Manager->OnCompleteQuestEventNative.AddLambda(
        [&SecondCompleteCallbacks](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>, bool)
        {
            ++SecondCompleteCallbacks;
        });

    First.Manager->SetArchiveData(FirstArchive);
    TestEqual(TEXT("Silent restore does not notify host observer"),
        Observer->GetReevaluationCount(), ReadsBeforeRestore);
    TestTrue(TEXT("Explicit host refresh sees restored eligibility"), Observer->RefreshAfterRestore());
    TestEqual(TEXT("Host refresh is one read"), Observer->GetReevaluationCount(), ReadsBeforeRestore + 1);
    First.Manager->SetArchiveData(FirstArchive);
    TestEqual(TEXT("Repeated restore remains silent until explicit refresh"),
        Observer->GetReevaluationCount(), ReadsBeforeRestore + 1);
    TestTrue(TEXT("Repeated explicit refresh sees the same state"), Observer->RefreshAfterRestore());
    TestEqual(TEXT("Two host refreshes are two reads"), Observer->GetReevaluationCount(), ReadsBeforeRestore + 2);
    TestTrue(TEXT("First manager returns to in-progress state"), First.Manager->IsQuestInProgress(First.StepInfo));
    TestTrue(TEXT("Second manager remains completed"), Second.Manager->IsQuestSuccess(Second.StepInfo));
    const auto* SecondAfter = Second.Manager->GetQuestData(Second.StepInfo);
    if (TestNotNull(TEXT("Second manager data remains present"), SecondAfter))
    {
        TestEqual(TEXT("Second manager completion count is isolated"),
            SecondAfter->SuccessCount, SecondBefore.SuccessCount);
        TestEqual(TEXT("Second manager accepted time is isolated"),
            SecondAfter->AcceptedTime, SecondBefore.AcceptedTime);
        TestEqual(TEXT("Second manager completed time is isolated"),
            SecondAfter->CompletedTime, SecondBefore.CompletedTime);
    }
    TestEqual(TEXT("First external reward is not rolled back"), First.Context->GetRewardCount(), 1);
    TestEqual(TEXT("Second external reward is unchanged"), Second.Context->GetRewardCount(), 1);
    TestEqual(TEXT("Restore fires no accept callback on first manager"), FirstAcceptCallbacks, 0);
    TestEqual(TEXT("Restore fires no complete callback on first manager"), FirstCompleteCallbacks, 0);
    TestEqual(TEXT("Restore cannot trigger completion on second manager"), SecondCompleteCallbacks, 0);

    First.Context->SetProviderState(true, false);
    TestFalse(TEXT("A later host fact change refreshes eligibility"), Observer->WasLastEligible());
    TestEqual(TEXT("Repeated restore did not duplicate host subscriptions"),
        Observer->GetReevaluationCount(), ReadsBeforeRestore + 3);
    Observer->Unbind();
    First.Manager->OnAcceptQuestEventNative.Remove(FirstAcceptHandle);
    First.Manager->OnCompleteQuestEventNative.Remove(FirstCompleteHandle);
    Second.Manager->OnCompleteQuestEventNative.Remove(SecondCompleteHandle);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorizonQuestDemoArchiveRepeatHandInTest,
    "Plugin.HorizonQuestDemo.HostArchive.RestoredRepeatableHandIn", ArchiveTestFlags)

bool FHorizonQuestDemoArchiveRepeatHandInTest::RunTest(const FString&)
{
    FNeutralQuestHostFixture Source;
    Source.StepGraph->SuperQuestRowName = NAME_None;
    MakeFactsReady(Source);
    TestTrue(TEXT("Source parent activates"), Source.Activate());
    TestTrue(TEXT("Source step completes through checked API"),
        Source.Manager->CompleteQuest(Source.StepInfo, Source.QuestContext(), true, false));
    FHorizonQuestArchiveData CompletedArchive;
    Source.Manager->GetArchiveData(CompletedArchive);
    if (!TestTrue(TEXT("Completed source has a valid snapshot"), !CompletedArchive.Data.IsEmpty()))
    {
        return false;
    }

    FNeutralQuestHostFixture Restored;
    Restored.StepGraph->SuperQuestRowName = NAME_None;
    MakeFactsReady(Restored);
    TestTrue(TEXT("Target parent activates before restore"), Restored.Activate());
    TStrongObjectPtr<UHorizonQuestDemoHandIn> HandIn(NewObject<UHorizonQuestDemoHandIn>());
    TestTrue(TEXT("Target binds hand-in before restore"),
        HandIn->Bind(Restored.Manager.Get(), Restored.Context.Get(), Restored.StepInfo));
    const FGuid StaleToken = HandIn->GetOperationToken();
    TestTrue(TEXT("Pre-restore operation has a token"), StaleToken.IsValid());

    int32 AcceptCallbacks = 0;
    int32 CompleteCallbacks = 0;
    const FDelegateHandle AcceptHandle = Restored.Manager->OnAcceptQuestEventNative.AddLambda(
        [&AcceptCallbacks](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>)
        {
            ++AcceptCallbacks;
        });
    const FDelegateHandle CompleteHandle = Restored.Manager->OnCompleteQuestEventNative.AddLambda(
        [&CompleteCallbacks](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>, bool)
        {
            ++CompleteCallbacks;
        });

    HandIn->RestoreArchive(CompletedArchive);
    HandIn->RestoreArchive(CompletedArchive);
    TestTrue(TEXT("Completed history restores"), Restored.Manager->IsQuestSuccess(Restored.StepInfo));
    TestFalse(TEXT("Pre-restore callback cannot submit"), HandIn->Submit(StaleToken));
    TestFalse(TEXT("Completed restore exposes no pending token"), HandIn->GetOperationToken().IsValid());
    TestEqual(TEXT("Restore does not accept a new quest"), AcceptCallbacks, 0);
    TestEqual(TEXT("Restore does not complete a quest"), CompleteCallbacks, 0);
    TestEqual(TEXT("Restore does not replay reward in target host"), Restored.Context->GetRewardCount(), 0);

    TestTrue(TEXT("Restored repeatable row accepts a new checked round"),
        Restored.Manager->AcceptQuest(Restored.StepInfo, Restored.QuestContext(), false));
    const FGuid FreshToken = HandIn->GetOperationToken();
    TestTrue(TEXT("New acceptance has a distinct token"), FreshToken.IsValid() && FreshToken != StaleToken);
    TestFalse(TEXT("Old callback cannot complete the new round"), HandIn->Submit(StaleToken));
    TestTrue(TEXT("Fresh host hand-in completes through checked API"), HandIn->Submit(FreshToken));
    const auto* RestoredStep = Restored.Manager->GetQuestData(Restored.StepInfo);
    if (TestNotNull(TEXT("Completed repeat has quest data"), RestoredStep))
    {
        TestEqual(TEXT("Restored history plus one new round"), RestoredStep->SuccessCount, 2);
    }
    TestEqual(TEXT("Only new action grants a target-host reward"), Restored.Context->GetRewardCount(), 1);
    TestEqual(TEXT("Only new action broadcasts acceptance"), AcceptCallbacks, 1);
    TestEqual(TEXT("Only new action broadcasts completion"), CompleteCallbacks, 1);
    HandIn->Unbind();
    Restored.Manager->OnAcceptQuestEventNative.Remove(AcceptHandle);
    Restored.Manager->OnCompleteQuestEventNative.Remove(CompleteHandle);
    return true;
}

#endif
