#if WITH_DEV_AUTOMATION_TESTS

#include "NeutralQuestTeachingSession.h"

#include "HorizonQuestMapOpenFixture.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

namespace
{
const FString TeachingMap(TEXT("/Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap"));

UWorld* FindGameWorld()
{
    if (!GEngine) return nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if ((Context.WorldType != EWorldType::PIE && Context.WorldType != EWorldType::Game) || !World)
        {
            continue;
        }
        const UPackage* Package = World->GetOutermost();
        if (Package && UWorld::RemovePIEPrefix(Package->GetName()) == TeachingMap)
        {
            return World;
        }
    }
    return nullptr;
}
}

BEGIN_DEFINE_SPEC(FHorizonQuestDemoTeachingSpec, "Game.HorizonQuestDemo.Teaching",
    EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
    FHorizonQuestMapOpenFixture MapOpenFixture;
    UWorld* TestWorld = nullptr;
    FNeutralQuestTeachingSession* Session = nullptr;
    bool RunOperator(const TCHAR* Verb);
END_DEFINE_SPEC(FHorizonQuestDemoTeachingSpec)

bool FHorizonQuestDemoTeachingSpec::RunOperator(const TCHAR* Verb)
{
    const FString Command = FString::Printf(TEXT("HorizonQuestDemo.Teaching %s"), Verb);
    const bool bDispatched = IConsoleManager::Get().ProcessUserConsoleInput(*Command, *GLog, TestWorld);
    TestTrue(*FString::Printf(TEXT("Operator console command dispatches: %s"), Verb), bDispatched);
    return bDispatched && Session && Session->WasLastActionAccepted();
}

void FHorizonQuestDemoTeachingSpec::Define()
{
    LatentBeforeEach([this](const FDoneDelegate& Done)
    {
        MapOpenFixture.Open(TeachingMap, Done, *this);
    });

    BeforeEach([this]()
    {
        TestWorld = FindGameWorld();
        if (!TestNotNull(TEXT("Teaching map has a game world"), TestWorld)) return;
        const UPackage* Package = TestWorld->GetOutermost();
        if (!TestNotNull(TEXT("Teaching world has a package"), Package)) return;
        TestEqual(TEXT("The requested Demo map was loaded"),
            UWorld::RemovePIEPrefix(Package->GetName()), TeachingMap);
        Session = FNeutralQuestTeachingSession::FindOrCreate(TestWorld);
        TestNotNull(TEXT("A map-scoped operator session is available"), Session);
    });

    AfterEach([this]()
    {
        if (TestWorld) FNeutralQuestTeachingSession::Release(TestWorld);
        Session = nullptr;
        TestWorld = nullptr;
        MapOpenFixture.Cleanup();
    });

    It("ExplicitHandIn", [this]()
    {
        if (!TestNotNull(TEXT("Operator session"), Session)) return;
        TestTrue(TEXT("Reset the collection example"), RunOperator(TEXT("reset-a")));
        const FNeutralQuestHostModel* Model = Session->GetModel();
        if (!TestNotNull(TEXT("Neutral model"), Model)) return;
        TestTrue(TEXT("Activate the quest"), RunOperator(TEXT("accept")));
        const FGuid Token = Session->GetHandIn()->GetOperationToken();
        TestTrue(TEXT("Acceptance creates a hand-in operation"), Token.IsValid());
        TestFalse(TEXT("An empty collection is ineligible"),
            Model->Manager->IsQuestCompletable(Model->StepInfo, Model->Context->AsQuestContext()));
        TestFalse(TEXT("Premature hand-in is rejected"), RunOperator(TEXT("handin")));
        TestTrue(TEXT("Rejected hand-in leaves the step active"), Model->Manager->IsQuestInProgress(Model->StepInfo));
        TestEqual(TEXT("Rejected hand-in grants no reward"), Model->Context->GetRewardCount(), 0);

        for (int32 Count = 1; Count <= 3; ++Count)
        {
            TestTrue(TEXT("Collect one neutral sample"), RunOperator(TEXT("collect")));
            TestEqual(TEXT("Host collection count advances"), Session->GetCollectedCount(), Count);
            TestEqual(TEXT("Eligibility matches the threshold"),
                Model->Manager->IsQuestCompletable(Model->StepInfo, Model->Context->AsQuestContext()), Count >= 3);
            TestTrue(TEXT("Collection alone never completes"), Model->Manager->IsQuestInProgress(Model->StepInfo));
            TestEqual(TEXT("Collection alone never rewards"), Model->Context->GetRewardCount(), 0);
        }
        TestTrue(TEXT("Make the provider unavailable at the threshold"), RunOperator(TEXT("unavailable")));
        TestFalse(TEXT("Unavailable provider prevents completion"),
            Model->Manager->IsQuestCompletable(Model->StepInfo, Model->Context->AsQuestContext()));
        TestFalse(TEXT("Unavailable provider rejects checked hand-in"), RunOperator(TEXT("handin")));
        TestEqual(TEXT("Unavailable provider grants no reward"), Model->Context->GetRewardCount(), 0);
        TestTrue(TEXT("Restore provider readiness"), RunOperator(TEXT("ready")));
        TestTrue(TEXT("Threshold becomes eligible again"),
            Model->Manager->IsQuestCompletable(Model->StepInfo, Model->Context->AsQuestContext()));
        TestEqual(TEXT("Readiness alone grants no reward"), Model->Context->GetRewardCount(), 0);
        TestTrue(TEXT("Losing a sample invalidates eligibility"),
            RunOperator(TEXT("lose")));
        TestFalse(TEXT("Changed facts are checked at hand-in"), RunOperator(TEXT("handin")));
        TestTrue(TEXT("Checked rejection leaves progress intact"), Model->Manager->IsQuestInProgress(Model->StepInfo));
        TestEqual(TEXT("Checked rejection grants no reward"), Model->Context->GetRewardCount(), 0);
        TestTrue(TEXT("Collect back to threshold"), RunOperator(TEXT("collect")));
        TestTrue(TEXT("Explicit valid hand-in completes"), RunOperator(TEXT("handin")));
        TestTrue(TEXT("Manager reports success"), Model->Manager->IsQuestSuccess(Model->StepInfo));
        const FHorizonQuestGraphNodeData* StepData = Model->Manager->GetQuestData(Model->StepInfo);
        if (TestNotNull(TEXT("Completed step data"), StepData))
        {
            TestEqual(TEXT("Exactly one successful round"), StepData->SuccessCount, 1);
        }
        TestEqual(TEXT("Exactly one external reward"), Model->Context->GetRewardCount(), 1);
        TestFalse(TEXT("Consumed operation cannot submit again"), RunOperator(TEXT("handin")));
        TestEqual(TEXT("Repeated callback cannot duplicate reward"), Model->Context->GetRewardCount(), 1);

        TStrongObjectPtr<UHorizonQuestDemoNeutralContext> PreviousContext(Model->Context.Get());
        TStrongObjectPtr<UHorizonQuestDemoConditionObserver> PreviousObserver(Session->GetObserver());
        TStrongObjectPtr<UHorizonQuestDemoHandIn> PreviousHandIn(Session->GetHandIn());
        const int32 PreviousReads = PreviousObserver->GetReevaluationCount();
        TestTrue(TEXT("Operator reset begins a fresh isolated attempt"), RunOperator(TEXT("reset-a")));
        const FNeutralQuestHostModel* FreshModel = Session->GetModel();
        if (!TestNotNull(TEXT("Fresh neutral model"), FreshModel)) return;
        TestTrue(TEXT("Reset replaces the context"), FreshModel->Context.Get() != PreviousContext.Get());
        TestEqual(TEXT("Reset clears collection count"), Session->GetCollectedCount(), 0);
        TestEqual(TEXT("Reset starts with no reward"), FreshModel->Context->GetRewardCount(), 0);
        TestNull(TEXT("Reset starts without accepted quest state"),
            FreshModel->Manager->GetQuestData(FreshModel->StepInfo));
        TestFalse(TEXT("Reset invalidates the old hand-in operation"),
            PreviousHandIn->GetOperationToken().IsValid());
        const int32 FreshReads = Session->GetObserver()->GetReevaluationCount();
        PreviousContext->SetProviderState(false, false);
        TestEqual(TEXT("Teardown removes old fact subscription"),
            PreviousObserver->GetReevaluationCount(), PreviousReads);
        TestEqual(TEXT("Old context cannot refresh fresh session"),
            Session->GetObserver()->GetReevaluationCount(), FreshReads);

        TStrongObjectPtr<UHorizonQuestDemoNeutralContext> TeardownContext(FreshModel->Context.Get());
        TStrongObjectPtr<UHorizonQuestDemoConditionObserver> TeardownObserver(Session->GetObserver());
        const int32 ReadsBeforeRelease = TeardownObserver->GetReevaluationCount();
        FNeutralQuestTeachingSession::Release(TestWorld);
        Session = nullptr;
        TeardownContext->SetProviderState(true, true);
        TestEqual(TEXT("Session teardown removes fact subscriptions"),
            TeardownObserver->GetReevaluationCount(), ReadsBeforeRelease);
        Session = FNeutralQuestTeachingSession::FindOrCreate(TestWorld);
        if (TestNotNull(TEXT("Same loaded map can create an isolated session"), Session))
        {
            TestNull(TEXT("A recreated session carries no previous model"), Session->GetModel());
        }
    });

    It("EarlyInteraction", [this]()
    {
        if (!TestNotNull(TEXT("Operator session"), Session)) return;
        TestTrue(TEXT("Reset the early-interaction example"),
            RunOperator(TEXT("reset-b")));
        const FNeutralQuestHostModel* Model = Session->GetModel();
        if (!TestNotNull(TEXT("Neutral model"), Model)) return;
        TestFalse(TEXT("Interaction begins unrecorded"), Model->Context->HasRecordedInteraction());
        TestTrue(TEXT("Interact before quest activation"), RunOperator(TEXT("interact")));
        TestTrue(TEXT("Host latches the early fact"), Model->Context->HasRecordedInteraction());
        TestNull(TEXT("No quest state exists before activation"), Model->Manager->GetQuestData(Model->StepInfo));
        TestFalse(TEXT("Early fact cannot hand in an inactive step"),
            RunOperator(TEXT("handin")));
        TestEqual(TEXT("Early fact grants no reward"), Model->Context->GetRewardCount(), 0);

        TestTrue(TEXT("Activate after the interaction"), RunOperator(TEXT("accept")));
        TestTrue(TEXT("Nested step is now active"), Model->Manager->IsQuestInProgress(Model->StepInfo));
        TestTrue(TEXT("Latched fact is recognized after activation"),
            Model->Manager->IsQuestCompletable(Model->StepInfo, Model->Context->AsQuestContext()));
        TestTrue(TEXT("Host eligibility display refreshes after accept"), Session->GetObserver()->WasLastEligible());
        TestEqual(TEXT("Eligibility is not completion"), Model->Context->GetRewardCount(), 0);
        TestTrue(TEXT("A later explicit hand-in completes"), RunOperator(TEXT("handin")));
        TestTrue(TEXT("Manager reports completion"), Model->Manager->IsQuestSuccess(Model->StepInfo));
        TestEqual(TEXT("One real hand-in grants one reward"), Model->Context->GetRewardCount(), 1);
    });

    It("ArchiveRestore", [this]()
    {
        if (!TestNotNull(TEXT("Operator session"), Session)) return;
        TestTrue(TEXT("Reset the Archive example"), RunOperator(TEXT("reset-c")));
        const FNeutralQuestHostModel* Model = Session->GetModel();
        if (!TestNotNull(TEXT("Neutral model"), Model)) return;
        TestTrue(TEXT("Activate before snapshot"), RunOperator(TEXT("accept")));
        const FGuid SnapshotToken = Session->GetHandIn()->GetOperationToken();
        TestTrue(TEXT("Snapshot has an active host operation"), SnapshotToken.IsValid());
        const FHorizonQuestGraphNodeData* BeforeData = Model->Manager->GetQuestData(Model->StepInfo);
        if (!TestNotNull(TEXT("Step exists at snapshot"), BeforeData)) return;
        const int32 SavedSuccessCount = BeforeData->SuccessCount;
        TestTrue(TEXT("Save whole-manager Archive"), RunOperator(TEXT("snapshot")));
        TestTrue(TEXT("Complete through checked host hand-in"), RunOperator(TEXT("handin")));
        TestTrue(TEXT("Mutation reaches completed state"), Model->Manager->IsQuestSuccess(Model->StepInfo));
        TestEqual(TEXT("Mutation grants one external reward"), Model->Context->GetRewardCount(), 1);
        TestTrue(TEXT("Make the external provider unavailable"),
            RunOperator(TEXT("unavailable")));

        int32 AcceptEffects = 0;
        int32 CompleteEffects = 0;
        const FDelegateHandle AcceptHandle = Model->Manager->OnAcceptQuestEventNative.AddLambda(
            [&AcceptEffects](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>)
            {
                ++AcceptEffects;
            });
        const FDelegateHandle CompleteHandle = Model->Manager->OnCompleteQuestEventNative.AddLambda(
            [&CompleteEffects](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>, bool)
            {
                ++CompleteEffects;
            });

        TestTrue(TEXT("Restore whole-manager Archive"), RunOperator(TEXT("restore")));
        TestTrue(TEXT("Step returns to in-progress"), Model->Manager->IsQuestInProgress(Model->StepInfo));
        const FHorizonQuestGraphNodeData* RestoredData = Model->Manager->GetQuestData(Model->StepInfo);
        if (TestNotNull(TEXT("Restored step data"), RestoredData))
        {
            TestEqual(TEXT("Success history returns to snapshot"), RestoredData->SuccessCount, SavedSuccessCount);
        }
        const FGuid FirstRestoredToken = Session->GetHandIn()->GetOperationToken();
        TestTrue(TEXT("Restore issues a new host operation"),
            FirstRestoredToken.IsValid() && FirstRestoredToken != SnapshotToken);
        TestFalse(TEXT("Provider state stays unavailable outside Archive"),
            Model->Context->IsCurrentConditionSatisfied());
        TestFalse(TEXT("Host refresh reads the still-unavailable provider"), Session->GetObserver()->WasLastEligible());
        TestEqual(TEXT("External reward is not rolled back"), Model->Context->GetRewardCount(), 1);
        TestFalse(TEXT("Pre-restore callback cannot submit restored step"),
            RunOperator(TEXT("stale")));

        TestTrue(TEXT("Repeated restore remains supported"), RunOperator(TEXT("restore")));
        const FGuid SecondRestoredToken = Session->GetHandIn()->GetOperationToken();
        TestTrue(TEXT("Repeated restore invalidates the previous operation"),
            SecondRestoredToken.IsValid() && SecondRestoredToken != FirstRestoredToken);
        TestEqual(TEXT("Restore emits no accept gameplay effect"), AcceptEffects, 0);
        TestEqual(TEXT("Restore emits no complete gameplay effect"), CompleteEffects, 0);
        TestEqual(TEXT("Repeated restore replays no reward"), Model->Context->GetRewardCount(), 1);
        Model->Manager->OnAcceptQuestEventNative.Remove(AcceptHandle);
        Model->Manager->OnCompleteQuestEventNative.Remove(CompleteHandle);
    });
}

#endif
