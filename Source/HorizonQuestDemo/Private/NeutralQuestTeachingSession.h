#pragma once

#include "CoreMinimal.h"
#include "NeutralQuestHostModel.h"
#include "NeutralQuestHandIn.h"
#include "Serialization/HorizonQuestArchive.h"

class UWorld;

enum class ENeutralQuestTeachingAction : uint8
{
    ResetHandIn,
    ResetEarlyInteraction,
    ResetArchive,
    ResetDependencyOptional,
    ResetFiniteRepeat,
    Accept,
    AcceptStep,
    CompletePrerequisite,
    CompleteOptional,
    Fail,
    Collect,
    LoseSample,
    Interact,
    ProviderReady,
    ProviderUnavailable,
    Submit,
    Snapshot,
    Restore,
    SubmitStale,
    ResetContextInspection,
};

// One private, transient session per loaded Demo map. Console and automation use Perform alike.
class FNeutralQuestTeachingSession
{
public:
    FNeutralQuestTeachingSession() = default;
    ~FNeutralQuestTeachingSession();

    static FNeutralQuestTeachingSession* FindOrCreate(UWorld* World);
    static FNeutralQuestTeachingSession* Find(UWorld* World);
    static void Release(UWorld* World);
    static void Shutdown();
    static void RunConsole(const TArray<FString>& Args, UWorld* World);

#if WITH_DEV_AUTOMATION_TESTS
    // Read-only observation: never creates a session or prolongs a world's lifetime.
    static bool HasSession(TWeakObjectPtr<UWorld> World);
#endif

    bool Perform(ENeutralQuestTeachingAction Action);
    void LogStatus() const;

    const FNeutralQuestHostModel* GetModel() const { return Model.Get(); }
    UHorizonQuestDemoHandIn* GetHandIn() const { return HandIn.Get(); }
    UHorizonQuestDemoConditionObserver* GetObserver() const { return Observer.Get(); }
    int32 GetCollectedCount() const { return CollectedCount; }
    bool WasLastActionAccepted() const { return bLastActionAccepted; }
    bool HasArchive() const { return bHasArchive; }
    FString GetScenarioLabel() const;

private:
    enum class EScenario : uint8
    {
        None, HandIn, EarlyInteraction, Archive, DependencyOptional, FiniteRepeat, ContextInspection
    };

    bool Reset(EScenario NewScenario);
    bool ExecuteAction(ENeutralQuestTeachingAction Action);
    void Clear();

    TUniquePtr<FNeutralQuestHostModel> Model;
    TStrongObjectPtr<UHorizonQuestDemoHandIn> HandIn;
    TStrongObjectPtr<UHorizonQuestDemoConditionObserver> Observer;
    FHorizonQuestArchiveData SavedArchive;
    FGuid SnapshotToken;
    EScenario Scenario = EScenario::None;
    int32 CollectedCount = 0;
    bool bHasArchive = false;
    bool bLastActionAccepted = false;
};
