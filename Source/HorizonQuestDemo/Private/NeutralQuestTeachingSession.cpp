#include "NeutralQuestTeachingSession.h"
#include "NeutralQuestTeachingPanel.h"
#include "NeutralQuestDiagnosticPanel.h"

#include "Engine/World.h"
#include "UObject/Package.h"

DEFINE_LOG_CATEGORY_STATIC(LogNeutralQuestTeaching, Log, All);

namespace
{
const FString TeachingMap(TEXT("/Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap"));

TMap<TWeakObjectPtr<UWorld>, TUniquePtr<FNeutralQuestTeachingSession>>& Sessions()
{
    static TMap<TWeakObjectPtr<UWorld>, TUniquePtr<FNeutralQuestTeachingSession>> Value;
    return Value;
}

FDelegateHandle& WorldCleanupHandle()
{
    static FDelegateHandle Value;
    return Value;
}

void OnWorldCleanup(UWorld* World, bool, bool)
{
    FNeutralQuestTeachingSession::Release(World);
}

bool IsTeachingWorld(const UWorld* World)
{
    if (!World || (World->WorldType != EWorldType::PIE && World->WorldType != EWorldType::Game))
    {
        return false;
    }
    const UPackage* Package = World->GetOutermost();
    return Package && UWorld::RemovePIEPrefix(Package->GetName()) == TeachingMap;
}

bool ParseAction(const FString& Name, ENeutralQuestTeachingAction& OutAction)
{
    const FString Lower = Name.ToLower();
    if (Lower == TEXT("reset-a")) OutAction = ENeutralQuestTeachingAction::ResetHandIn;
    else if (Lower == TEXT("reset-b")) OutAction = ENeutralQuestTeachingAction::ResetEarlyInteraction;
    else if (Lower == TEXT("reset-c")) OutAction = ENeutralQuestTeachingAction::ResetArchive;
    else if (Lower == TEXT("reset-d")) OutAction = ENeutralQuestTeachingAction::ResetDependencyOptional;
    else if (Lower == TEXT("reset-e")) OutAction = ENeutralQuestTeachingAction::ResetFiniteRepeat;
    else if (Lower == TEXT("reset-context")) OutAction = ENeutralQuestTeachingAction::ResetContextInspection;
    else if (Lower == TEXT("accept")) OutAction = ENeutralQuestTeachingAction::Accept;
    else if (Lower == TEXT("accept-step")) OutAction = ENeutralQuestTeachingAction::AcceptStep;
    else if (Lower == TEXT("prerequisite")) OutAction = ENeutralQuestTeachingAction::CompletePrerequisite;
    else if (Lower == TEXT("optional")) OutAction = ENeutralQuestTeachingAction::CompleteOptional;
    else if (Lower == TEXT("fail")) OutAction = ENeutralQuestTeachingAction::Fail;
    else if (Lower == TEXT("collect")) OutAction = ENeutralQuestTeachingAction::Collect;
    else if (Lower == TEXT("lose")) OutAction = ENeutralQuestTeachingAction::LoseSample;
    else if (Lower == TEXT("interact")) OutAction = ENeutralQuestTeachingAction::Interact;
    else if (Lower == TEXT("ready")) OutAction = ENeutralQuestTeachingAction::ProviderReady;
    else if (Lower == TEXT("unavailable")) OutAction = ENeutralQuestTeachingAction::ProviderUnavailable;
    else if (Lower == TEXT("handin")) OutAction = ENeutralQuestTeachingAction::Submit;
    else if (Lower == TEXT("snapshot")) OutAction = ENeutralQuestTeachingAction::Snapshot;
    else if (Lower == TEXT("restore")) OutAction = ENeutralQuestTeachingAction::Restore;
    else if (Lower == TEXT("stale")) OutAction = ENeutralQuestTeachingAction::SubmitStale;
    else return false;
    return true;
}
}

FNeutralQuestTeachingSession::~FNeutralQuestTeachingSession()
{
    Clear();
}

FNeutralQuestTeachingSession* FNeutralQuestTeachingSession::FindOrCreate(UWorld* World)
{
    if (!IsTeachingWorld(World))
    {
        return nullptr;
    }
    if (!WorldCleanupHandle().IsValid())
    {
        WorldCleanupHandle() = FWorldDelegates::OnWorldCleanup.AddStatic(&OnWorldCleanup);
    }
    TUniquePtr<FNeutralQuestTeachingSession>& Session = Sessions().FindOrAdd(TWeakObjectPtr<UWorld>(World));
    if (!Session)
    {
        Session = MakeUnique<FNeutralQuestTeachingSession>();
    }
    return Session.Get();
}

FNeutralQuestTeachingSession* FNeutralQuestTeachingSession::Find(UWorld* World)
{
    const TUniquePtr<FNeutralQuestTeachingSession>* Session = Sessions().Find(TWeakObjectPtr<UWorld>(World));
    return Session ? Session->Get() : nullptr;
}

void FNeutralQuestTeachingSession::Release(UWorld* World)
{
    FNeutralQuestDiagnosticPanel::CloseWorld(World);
    FNeutralQuestTeachingPanel::CloseWorld(World);
    Sessions().Remove(TWeakObjectPtr<UWorld>(World));
}

#if WITH_DEV_AUTOMATION_TESTS
bool FNeutralQuestTeachingSession::HasSession(TWeakObjectPtr<UWorld> World)
{
    return Sessions().Contains(World);
}
#endif

void FNeutralQuestTeachingSession::Shutdown()
{
    FNeutralQuestDiagnosticPanel::Shutdown();
    FNeutralQuestTeachingPanel::Shutdown();
    if (WorldCleanupHandle().IsValid())
    {
        FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle());
        WorldCleanupHandle().Reset();
    }
    Sessions().Empty();
}

void FNeutralQuestTeachingSession::RunConsole(const TArray<FString>& Args, UWorld* World)
{
    FNeutralQuestTeachingSession* Session = FindOrCreate(World);
    if (!Session)
    {
        UE_LOG(LogNeutralQuestTeaching, Warning, TEXT("Load the Demo map in a game or PIE world first."));
        return;
    }
    if (Args.Num() == 1 && Args[0].Equals(TEXT("status"), ESearchCase::IgnoreCase))
    {
        Session->LogStatus();
        return;
    }
    ENeutralQuestTeachingAction Action;
    if (Args.Num() != 1 || !ParseAction(Args[0], Action))
    {
        UE_LOG(LogNeutralQuestTeaching, Warning,
            TEXT("Use HorizonQuestDemo.Teaching <reset-a|reset-b|reset-c|reset-d|reset-e|reset-context|accept|")
            TEXT("accept-step|prerequisite|optional|fail|collect|lose|interact|")
            TEXT("ready|unavailable|handin|snapshot|restore|stale|status>."));
        return;
    }
    const bool bAccepted = Session->Perform(Action);
    UE_LOG(LogNeutralQuestTeaching, Display, TEXT("Action %s: %s"), *Args[0],
        bAccepted ? TEXT("accepted") : TEXT("rejected"));
    Session->LogStatus();
}

bool FNeutralQuestTeachingSession::Reset(EScenario NewScenario)
{
    Clear();
    Model = MakeUnique<FNeutralQuestHostModel>();
    if (NewScenario == EScenario::DependencyOptional) Model->ConfigureDependencyOptional();
    if (NewScenario == EScenario::FiniteRepeat) Model->ConfigureFiniteRepeat();
    if (NewScenario == EScenario::ContextInspection) Model->ConfigureDiagnosticContext();
    HandIn.Reset(NewObject<UHorizonQuestDemoHandIn>());
    Observer.Reset(NewObject<UHorizonQuestDemoConditionObserver>());
    if (!HandIn->Bind(Model->Manager.Get(), Model->Context.Get(), Model->StepInfo) ||
        !Observer->Bind(Model->Manager.Get(), Model->Context.Get(), Model->StepInfo))
    {
        Clear();
        return false;
    }
    Scenario = NewScenario;
    if (Scenario != EScenario::EarlyInteraction)
    {
        Model->Context->RecordInteraction();
    }
    Model->Context->SetProviderState(true,
        Scenario != EScenario::HandIn && Scenario != EScenario::FiniteRepeat);
    return true;
}

void FNeutralQuestTeachingSession::Clear()
{
    if (Observer.Get()) Observer->Unbind();
    if (HandIn.Get()) HandIn->Unbind();
    Observer.Reset();
    HandIn.Reset();
    Model.Reset();
    SavedArchive.Data.Reset();
    SnapshotToken.Invalidate();
    Scenario = EScenario::None;
    CollectedCount = 0;
    bHasArchive = false;
    bLastActionAccepted = false;
}

bool FNeutralQuestTeachingSession::Perform(ENeutralQuestTeachingAction Action)
{
    bLastActionAccepted = ExecuteAction(Action);
    return bLastActionAccepted;
}

FString FNeutralQuestTeachingSession::GetScenarioLabel() const
{
    switch (Scenario)
    {
    case EScenario::HandIn: return TEXT("A");
    case EScenario::EarlyInteraction: return TEXT("B");
    case EScenario::Archive: return TEXT("C");
    case EScenario::DependencyOptional: return TEXT("D");
    case EScenario::FiniteRepeat: return TEXT("E");
    case EScenario::ContextInspection: return TEXT("F");
    default: return TEXT("None");
    }
}

bool FNeutralQuestTeachingSession::ExecuteAction(ENeutralQuestTeachingAction Action)
{
    switch (Action)
    {
    case ENeutralQuestTeachingAction::ResetHandIn: return Reset(EScenario::HandIn);
    case ENeutralQuestTeachingAction::ResetEarlyInteraction: return Reset(EScenario::EarlyInteraction);
    case ENeutralQuestTeachingAction::ResetArchive: return Reset(EScenario::Archive);
    case ENeutralQuestTeachingAction::ResetDependencyOptional: return Reset(EScenario::DependencyOptional);
    case ENeutralQuestTeachingAction::ResetFiniteRepeat: return Reset(EScenario::FiniteRepeat);
    case ENeutralQuestTeachingAction::ResetContextInspection: return Reset(EScenario::ContextInspection);
    default: break;
    }
    if (!Model || !HandIn.Get())
    {
        return false;
    }

    switch (Action)
    {
    case ENeutralQuestTeachingAction::Accept:
        if (Scenario == EScenario::FiniteRepeat)
            return Model->Manager->AcceptQuest(Model->StepInfo, Model->QuestContext(), false);
        return Model->Activate();
    case ENeutralQuestTeachingAction::AcceptStep:
        if (Scenario != EScenario::DependencyOptional) return false;
        return Model->Manager->AcceptQuest(Model->StepInfo, Model->QuestContext(), false);
    case ENeutralQuestTeachingAction::CompletePrerequisite:
        if (Scenario != EScenario::DependencyOptional) return false;
        return Model->Manager->CompleteQuest(Model->PrerequisiteInfo, Model->QuestContext(), true, false);
    case ENeutralQuestTeachingAction::CompleteOptional:
        if (Scenario != EScenario::DependencyOptional) return false;
        return Model->Manager->CompleteQuest(Model->OptionalInfo, Model->QuestContext(), true, false);
    case ENeutralQuestTeachingAction::Fail:
        if (Scenario != EScenario::FiniteRepeat) return false;
        return Model->Manager->CompleteQuest(Model->StepInfo, Model->QuestContext(), false, false);
    case ENeutralQuestTeachingAction::Collect:
        if (Scenario != EScenario::HandIn) return false;
        ++CollectedCount;
        Model->Context->SetProviderState(true, CollectedCount >= 3);
        return true;
    case ENeutralQuestTeachingAction::LoseSample:
        if (Scenario != EScenario::HandIn || CollectedCount == 0) return false;
        --CollectedCount;
        Model->Context->SetProviderState(true, CollectedCount >= 3);
        return true;
    case ENeutralQuestTeachingAction::Interact:
        if (Scenario != EScenario::EarlyInteraction) return false;
        Model->Context->RecordInteraction();
        return true;
    case ENeutralQuestTeachingAction::ProviderReady:
        if (Scenario != EScenario::Archive && Scenario != EScenario::HandIn &&
            Scenario != EScenario::FiniteRepeat) return false;
        Model->Context->SetProviderState(true, Scenario != EScenario::HandIn || CollectedCount >= 3);
        return true;
    case ENeutralQuestTeachingAction::ProviderUnavailable:
        if (Scenario != EScenario::Archive && Scenario != EScenario::HandIn &&
            Scenario != EScenario::FiniteRepeat) return false;
        Model->Context->SetProviderState(false, false);
        return true;
    case ENeutralQuestTeachingAction::Submit:
        return HandIn->Submit(HandIn->GetOperationToken());
    case ENeutralQuestTeachingAction::Snapshot:
        if (Scenario != EScenario::Archive) return false;
        Model->Manager->GetArchiveData(SavedArchive);
        bHasArchive = !SavedArchive.Data.IsEmpty();
        SnapshotToken = HandIn->GetOperationToken();
        return bHasArchive;
    case ENeutralQuestTeachingAction::Restore:
        if (Scenario != EScenario::Archive || !bHasArchive) return false;
        HandIn->RestoreArchive(SavedArchive);
        if (Observer.Get()) Observer->RefreshAfterRestore();
        return true;
    case ENeutralQuestTeachingAction::SubmitStale:
        return HandIn->Submit(SnapshotToken);
    default:
        return false;
    }
}

void FNeutralQuestTeachingSession::LogStatus() const
{
    if (!Model)
    {
        UE_LOG(LogNeutralQuestTeaching, Display, TEXT("No scenario. Run reset-a through reset-e or reset-context."));
        return;
    }
    UE_LOG(LogNeutralQuestTeaching, Display,
        TEXT("collected=%d interaction=%d condition=%d active=%d eligible=%d complete=%d ")
        TEXT("rewards=%d token=%d archive=%d"),
        CollectedCount,
        Model->Context->HasRecordedInteraction(),
        Model->Context->IsCurrentConditionSatisfied(),
        Model->Manager->IsQuestInProgress(Model->StepInfo),
        Model->Manager->IsQuestCompletable(Model->StepInfo, Model->Context->AsQuestContext()),
        Model->Manager->IsQuestSuccess(Model->StepInfo),
        Model->Context->GetRewardCount(),
        HandIn.Get() && HandIn->GetOperationToken().IsValid(),
        bHasArchive);
    if (Scenario == EScenario::DependencyOptional)
    {
        UE_LOG(LogNeutralQuestTeaching, Display, TEXT("parent_complete=%d prerequisite_complete=%d optional_complete=%d"),
            Model->Manager->IsQuestSuccess(Model->ParentInfo),
            Model->Manager->IsQuestSuccess(Model->PrerequisiteInfo),
            Model->Manager->IsQuestSuccess(Model->OptionalInfo));
    }
    if (Scenario == EScenario::FiniteRepeat)
    {
        const FHorizonQuestGraphNodeData* Data = Model->Manager->GetQuestData(Model->StepInfo);
        UE_LOG(LogNeutralQuestTeaching, Display, TEXT("success_count=%d failed_count=%d cap=2"),
            Data ? Data->SuccessCount : 0, Data ? Data->FailedCount : 0);
    }
}
