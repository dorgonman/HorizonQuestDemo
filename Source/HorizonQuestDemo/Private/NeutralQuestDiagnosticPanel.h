#pragma once

#include "CoreMinimal.h"
#include "HorizonQuestEligibility.h"

class SWidget;
class SWindow;
class UWorld;

enum class ENeutralQuestDiagnosticContext : uint8
{
    Neutral,
    Wrong,
    None
};

// Demo-private read projection. It never owns a world, session, manager or quest table.
struct FNeutralQuestDiagnosticSnapshot
{
    FHorizonQuestInfo SelectedQuest;
    EHorizonQuestState QuestState = EHorizonQuestState::Init;
    FHorizonQuestEligibilityDiagnostic Accept;
    FHorizonQuestEligibilityDiagnostic Complete;
    EHorizonQuestEligibilityPhase SelectedPhase = EHorizonQuestEligibilityPhase::Accept;
    ENeutralQuestDiagnosticContext ContextMode = ENeutralQuestDiagnosticContext::Neutral;
    FString RequirementDisplayText;
};

// Opt-in adjacent inspector. Quest transitions remain in the existing teaching entrypoint.
class FNeutralQuestDiagnosticPanel
{
public:
    static bool Show(UWorld* World);
    static void CloseWorld(UWorld* World);
    static void Shutdown();
    static void RunConsole(const TArray<FString>& Args, UWorld* World);

#if WITH_DEV_AUTOMATION_TESTS
    static bool HasPanel(TWeakObjectPtr<UWorld> World);
    static TSharedPtr<SWindow> GetWindow(UWorld* World);
    static TSharedPtr<SWidget> GetControl(UWorld* World, FName Name);
    static bool GetSnapshot(UWorld* World, FNeutralQuestDiagnosticSnapshot& OutSnapshot);
    static uint64 GetGeneration(UWorld* World);
    static uint32 GetRefreshCount(UWorld* World);
    static FString GetStatus(UWorld* World);
#endif
};
