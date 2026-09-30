#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "NeutralQuestTeachingSession.h"

#include "HorizonQuestMapOpenFixture.h"
#include "Engine/Engine.h"
#include "Editor.h"
#include "LevelEditor.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationEditorCommon.h"
#include "Misc/AutomationTest.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"

namespace
{
const FString TeachingMap(TEXT("/Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap"));

void StartOwnedPIE()
{
    TStrongObjectPtr<ULevelEditorPlaySettings> Settings(NewObject<ULevelEditorPlaySettings>());
    Settings->SetPlayNetMode(EPlayNetMode::PIE_Standalone);
    Settings->SetPlayNumberOfClients(1);
    Settings->SetRunUnderOneProcess(true);
    Settings->GameGetsMouseControl = false;
    FRequestPlaySessionParams Params;
    Params.WorldType = EPlaySessionWorldType::PlayInEditor;
    Params.EditorPlaySettings = Settings.Get();
    Params.DestinationSlateViewport =
        FModuleManager::LoadModuleChecked<FLevelEditorModule>(TEXT("LevelEditor")).GetFirstActiveViewport();
    GEditor->RequestPlaySession(Params);
    // Match the existing CQTest start route; do not enqueue PIE behind a blocking spec predicate.
    GEditor->StartQueuedPlaySessionRequest();
}

UWorld* TeachingWorld()
{
    if (!GEngine) return nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (World && (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) &&
            UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) == TeachingMap)
        {
            return World;
        }
    }
    return nullptr;
}
}

BEGIN_DEFINE_SPEC(FHorizonQuestDemoTeachingLifecycleSpec, "Game.HorizonQuestDemo.TeachingLifecycle",
    EAutomationTestFlags::ProductFilter | EAutomationTestFlags::EditorContext)
    FHorizonQuestMapOpenFixture MapOpenFixture;
    TWeakObjectPtr<UWorld> OldWorld;
    TWeakObjectPtr<UHorizonQuestManagerComponent> OldManager;
    TWeakObjectPtr<UHorizonQuestDemoNeutralContext> WeakContext;
    TStrongObjectPtr<UHorizonQuestDemoNeutralContext> OldContext;
    TStrongObjectPtr<UHorizonQuestDemoHandIn> OldHandIn;
    TStrongObjectPtr<UHorizonQuestDemoConditionObserver> OldObserver;
    FGuid OldToken;
    FDelegateHandle CleanupHandle;
    int32 CleanupCount = 0;
    int32 OldReads = 0;
    int32 TravelRound = 0;
    bool bOwnsPIE = false;
    void TravelRoundTrip(const FDoneDelegate& Done);
END_DEFINE_SPEC(FHorizonQuestDemoTeachingLifecycleSpec)

void FHorizonQuestDemoTeachingLifecycleSpec::TravelRoundTrip(const FDoneDelegate& Done)
{
    UWorld* World = TeachingWorld();
    if (!TestNotNull(TEXT("Engine loaded the teaching world"), World))
    {
        Done.ExecuteIfBound();
        return;
    }
    FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::FindOrCreate(World);
    if (!TestNotNull(TEXT("World-scoped session"), Session))
    {
        Done.ExecuteIfBound();
        return;
    }
    if (!TestTrue(TEXT("Create an Archive scenario"), Session->Perform(ENeutralQuestTeachingAction::ResetArchive)) ||
        !TestTrue(TEXT("Checked activation"), Session->Perform(ENeutralQuestTeachingAction::Accept)) ||
        !TestTrue(TEXT("Save a snapshot before unloading"), Session->Perform(ENeutralQuestTeachingAction::Snapshot)))
    {
        Done.ExecuteIfBound();
        return;
    }
    OldWorld = World;
    const FNeutralQuestHostModel* Model = Session->GetModel();
    OldManager = Model->Manager.Get();
    WeakContext = Model->Context.Get();
    OldContext.Reset(Model->Context.Get());
    OldHandIn.Reset(Session->GetHandIn());
    OldObserver.Reset(Session->GetObserver());
    OldToken = OldHandIn->GetOperationToken();
    OldReads = OldObserver->GetReevaluationCount();
    CleanupCount = 0;
    CleanupHandle = FWorldDelegates::OnWorldCleanup.AddLambda([this](UWorld* Cleaned, bool, bool)
    {
        if (OldWorld == Cleaned) ++CleanupCount;
    });

    // EndPlayMap owns the real PIE teardown; never call Release or broadcast cleanup here.
    GEditor->EndPlayMap();
        TestTrue(TEXT("Engine PIE teardown emitted old-world cleanup"), CleanupCount > 0);
        TestFalse(TEXT("Cleanup removed the old world entry"), FNeutralQuestTeachingSession::HasSession(OldWorld));
        TestFalse(TEXT("Cleanup invalidates the retained old operation"), OldHandIn->GetOperationToken().IsValid());
        TestFalse(TEXT("Delayed old callback is rejected"), OldHandIn->Submit(OldToken));
        OldContext->SetProviderState(false, false);
        TestEqual(TEXT("Old fact subscription is disconnected"), OldObserver->GetReevaluationCount(), OldReads);
        TestEqual(TEXT("Unloading causes no completion reward"), OldContext->GetRewardCount(), 0);
        FWorldDelegates::OnWorldCleanup.Remove(CleanupHandle);
        CleanupHandle.Reset();

        StartOwnedPIE();
        MapOpenFixture.Open(TeachingMap, FDoneDelegate::CreateLambda([this, Done]()
        {
            UWorld* FreshWorld = TeachingWorld();
            if (!TestNotNull(TEXT("Engine recreated the teaching world"), FreshWorld))
            {
                Done.ExecuteIfBound();
                return;
            }
            TestTrue(TEXT("Replacement is a different UObject identity"), OldWorld != FreshWorld);
            FNeutralQuestTeachingSession* Fresh = FNeutralQuestTeachingSession::FindOrCreate(FreshWorld);
            if (!TestNotNull(TEXT("Fresh world has its own session"), Fresh))
            {
                Done.ExecuteIfBound();
                return;
            }
            TestNull(TEXT("No model survives PIE teardown"), Fresh->GetModel());
            TestFalse(TEXT("Old Archive cannot restore into a fresh session"),
                Fresh->Perform(ENeutralQuestTeachingAction::Restore));
            if (!TestTrue(TEXT("Initialize a new early-interaction session"),
                Fresh->Perform(ENeutralQuestTeachingAction::ResetEarlyInteraction)))
            {
                Done.ExecuteIfBound();
                return;
            }
            TestFalse(TEXT("Fresh session has no old interaction fact"),
                Fresh->GetModel()->Context->HasRecordedInteraction());
            TestEqual(TEXT("Fresh collection starts empty"), Fresh->GetCollectedCount(), 0);
            TestEqual(TEXT("Fresh reward history starts empty"), Fresh->GetModel()->Context->GetRewardCount(), 0);
            TestFalse(TEXT("Fresh session has no accepted operation"), Fresh->GetHandIn()->GetOperationToken().IsValid());
            if (!TestTrue(TEXT("Record a fresh fact"), Fresh->Perform(ENeutralQuestTeachingAction::Interact)) ||
                !TestTrue(TEXT("Create a valid replacement operation"), Fresh->Perform(ENeutralQuestTeachingAction::Accept)))
            {
                Done.ExecuteIfBound();
                return;
            }
            TestTrue(TEXT("Replacement operation is active and distinct"),
                Fresh->GetHandIn()->GetOperationToken().IsValid() && Fresh->GetHandIn()->GetOperationToken() != OldToken);
            const int32 FreshReads = Fresh->GetObserver()->GetReevaluationCount();
            OldContext->SetProviderState(true, true);
            TestFalse(TEXT("Stale callback still cannot submit"), OldHandIn->Submit(OldToken));
            TestEqual(TEXT("Old facts cannot notify the replacement observer"),
                Fresh->GetObserver()->GetReevaluationCount(), FreshReads);
            TestFalse(TEXT("Old token cannot submit to the fresh hand-in"), Fresh->GetHandIn()->Submit(OldToken));
            TestTrue(TEXT("Stale token leaves the eligible replacement in progress"),
                Fresh->GetModel()->Manager->IsQuestInProgress(Fresh->GetModel()->StepInfo));
            TestEqual(TEXT("Stale callbacks grant no replacement reward"), Fresh->GetModel()->Context->GetRewardCount(), 0);

            // Held objects are independent observations, not a claim they should be collected early.
            OldObserver.Reset();
            OldHandIn.Reset();
            OldContext.Reset();
            CollectGarbage(RF_NoFlags);
            TestFalse(TEXT("Released old host context is reclaimed"), WeakContext.IsValid());
            TestFalse(TEXT("Released old manager is reclaimed"), OldManager.IsValid());
            TestFalse(TEXT("Engine no longer retains the departed world"), OldWorld.IsValid());
            if (++TravelRound < 2) TravelRoundTrip(Done);
            else Done.ExecuteIfBound();
        }), *this);
}

void FHorizonQuestDemoTeachingLifecycleSpec::Define()
{
    LatentBeforeEach(FTimespan::FromSeconds(60),
        [this](const FDoneDelegate& Done)
        {
            bOwnsPIE = false;
            if (!TestNotNull(TEXT("Editor is available"), GEditor) ||
                !TestNull(TEXT("The isolated test owns its PIE session"), GEditor->PlayWorld))
            {
                Done.ExecuteIfBound();
                return;
            }
            FAutomationEditorCommonUtils::LoadMap(TeachingMap);
            StartOwnedPIE();
            bOwnsPIE = true;
            MapOpenFixture.Open(TeachingMap, Done, *this);
        });
    AfterEach([this]()
    {
        if (CleanupHandle.IsValid()) FWorldDelegates::OnWorldCleanup.Remove(CleanupHandle);
        CleanupHandle.Reset();
        OldObserver.Reset();
        OldHandIn.Reset();
        OldContext.Reset();
        MapOpenFixture.Cleanup();
        if (bOwnsPIE && GEditor && GEditor->PlayWorld) GEditor->EndPlayMap();
        bOwnsPIE = false;
    });
    LatentIt("EngineOwnedUnloadAndRecreation", FTimespan::FromSeconds(120), [this](const FDoneDelegate& Done)
    {
        TravelRound = 0;
        TravelRoundTrip(Done);
    });

    It("EngineOwnedConcurrentWorldIsolation", [this]()
    {
        UWorld* WorldA = TeachingWorld();
        if (!TestNotNull(TEXT("Loaded PIE world A"), WorldA)) return;
        FNeutralQuestTeachingSession* SessionA = FNeutralQuestTeachingSession::FindOrCreate(WorldA);
        if (!TestNotNull(TEXT("Session A"), SessionA) ||
            !TestTrue(TEXT("Initialize A"), SessionA->Perform(ENeutralQuestTeachingAction::ResetArchive)) ||
            !TestTrue(TEXT("Checked accept A"), SessionA->Perform(ENeutralQuestTeachingAction::Accept))) return;

        // The established CQTest world-owner pattern, not an asset-loaded second PIE/client.
        UPackage* PackageB = CreatePackage(TEXT("/Game/_HorizonQuestDemo/Map/UEDPIE_99_HorizonQuestDemoMap"));
        UWorld* WorldB = UWorld::CreateWorld(EWorldType::Game, false, TEXT("HorizonQuestDemoMap"), PackageB);
        if (!TestNotNull(TEXT("Engine creates initialized secondary world B"), WorldB)) return;
        FWorldContext& ContextB = GEngine->CreateNewWorldContext(EWorldType::Game);
        ContextB.SetCurrentWorld(WorldB);
        WorldB->InitializeActorsForPlay(FURL());
        FNeutralQuestTeachingSession* SessionB = FNeutralQuestTeachingSession::FindOrCreate(WorldB);
        if (TestNotNull(TEXT("Concurrent supported world B has its own session"), SessionB) &&
            TestTrue(TEXT("Initialize B"), SessionB->Perform(ENeutralQuestTeachingAction::ResetEarlyInteraction)) &&
            TestTrue(TEXT("Record B fact"), SessionB->Perform(ENeutralQuestTeachingAction::Interact)) &&
            TestTrue(TEXT("Checked accept B"), SessionB->Perform(ENeutralQuestTeachingAction::Accept)))
        {
            const FGuid TokenB = SessionB->GetHandIn()->GetOperationToken();
            const int32 ReadsB = SessionB->GetObserver()->GetReevaluationCount();
            TStrongObjectPtr<UHorizonQuestDemoHandIn> HandInA(SessionA->GetHandIn());
            TStrongObjectPtr<UHorizonQuestDemoNeutralContext> FactsA(SessionA->GetModel()->Context.Get());
            const FGuid TokenA = HandInA->GetOperationToken();
            const TWeakObjectPtr<UWorld> WeakA(WorldA);
            int32 CleanupA = 0;
            const FDelegateHandle Handle = FWorldDelegates::OnWorldCleanup.AddLambda(
                [WorldA, &CleanupA](UWorld* World, bool, bool) { if (World == WorldA) ++CleanupA; });
            GEditor->EndPlayMap();
            FWorldDelegates::OnWorldCleanup.Remove(Handle);
            TestTrue(TEXT("Engine really cleaned world A"), CleanupA > 0);
            TestFalse(TEXT("World A's session was removed"), FNeutralQuestTeachingSession::HasSession(WeakA));
            const bool bSessionBAlive = TestTrue(TEXT("Registered world B and its session remain alive"),
                GEngine->GetWorldContextFromWorld(WorldB) && FNeutralQuestTeachingSession::HasSession(WorldB));
            FactsA->SetProviderState(false, false);
            TestFalse(TEXT("A's delayed callback is disconnected"), HandInA->Submit(TokenA));
            // If the exact regression under test destroys B, never dereference its stale session pointer.
            if (bSessionBAlive)
            {
                TestEqual(TEXT("A cleanup/facts cannot refresh B"), SessionB->GetObserver()->GetReevaluationCount(), ReadsB);
                TestEqual(TEXT("B keeps its operation token"), SessionB->GetHandIn()->GetOperationToken(), TokenB);
                TestTrue(TEXT("B retains its independently satisfied fact"),
                    SessionB->GetModel()->Context->HasRecordedInteraction());
                TestEqual(TEXT("A cleanup grants no B reward"), SessionB->GetModel()->Context->GetRewardCount(), 0);
                TestTrue(TEXT("B remains operable through checked hand-in"), SessionB->Perform(ENeutralQuestTeachingAction::Submit));
                TestEqual(TEXT("B grants only its own one reward"), SessionB->GetModel()->Context->GetRewardCount(), 1);
            }
        }
        const TWeakObjectPtr<UWorld> WeakB(WorldB);
        GEngine->ShutdownWorldNetDriver(WorldB);
        WorldB->DestroyWorld(true);
        WorldB->SetPhysicsScene(nullptr);
        GEngine->DestroyWorldContext(WorldB);
        WorldB->RemoveFromRoot();
        TestFalse(TEXT("Engine destruction removes B's session"), FNeutralQuestTeachingSession::HasSession(WeakB));
    });

    It("UnsupportedWorldAndRepeatedReleaseControl", [this]()
    {
        TestNull(TEXT("Null worlds are rejected"), FNeutralQuestTeachingSession::FindOrCreate(nullptr));
        TestNull(TEXT("Editor preview of the teaching map is rejected"),
            FNeutralQuestTeachingSession::FindOrCreate(GEditor->GetEditorWorldContext().World()));
        UWorld* WrongWorld = UWorld::CreateWorld(EWorldType::Game, false, TEXT("TeachingWrongMap"));
        if (TestNotNull(TEXT("Wrong-map control world"), WrongWorld))
        {
            TestNull(TEXT("A Game world outside the teaching map is rejected"),
                FNeutralQuestTeachingSession::FindOrCreate(WrongWorld));
            WrongWorld->DestroyWorld(true);
            WrongWorld->RemoveFromRoot();
        }
        UWorld* World = TeachingWorld();
        if (!TestNotNull(TEXT("Teaching world"), World)) return;
        FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::FindOrCreate(World);
        if (!TestNotNull(TEXT("Control session"), Session) ||
            !TestTrue(TEXT("Initialize control"), Session->Perform(ENeutralQuestTeachingAction::ResetArchive)) ||
            !TestTrue(TEXT("Accept control"), Session->Perform(ENeutralQuestTeachingAction::Accept))) return;
        TStrongObjectPtr<UHorizonQuestDemoHandIn> HandIn(Session->GetHandIn());
        TStrongObjectPtr<UHorizonQuestDemoNeutralContext> Facts(Session->GetModel()->Context.Get());
        TStrongObjectPtr<UHorizonQuestDemoConditionObserver> Observer(Session->GetObserver());
        const FGuid Token = HandIn->GetOperationToken();
        const int32 Reads = Observer->GetReevaluationCount();
        // Deliberately a control; it is not the real Engine-unload proof above.
        FNeutralQuestTeachingSession::Release(World);
        FNeutralQuestTeachingSession::Release(World);
        TestFalse(TEXT("Repeated release leaves no entry"), FNeutralQuestTeachingSession::HasSession(World));
        Facts->SetProviderState(false, false);
        TestFalse(TEXT("Released callback is rejected"), HandIn->Submit(Token));
        TestEqual(TEXT("Repeated release remains unsubscribed"), Observer->GetReevaluationCount(), Reads);
        TestEqual(TEXT("Repeated release grants no effect"), Facts->GetRewardCount(), 0);
        FNeutralQuestTeachingSession* Fresh = FNeutralQuestTeachingSession::FindOrCreate(World);
        if (TestNotNull(TEXT("Control can create a fresh session"), Fresh))
        {
            TestNull(TEXT("No control model survives"), Fresh->GetModel());
            TestFalse(TEXT("No control Archive survives"), Fresh->Perform(ENeutralQuestTeachingAction::Restore));
        }
    });
}

#endif
