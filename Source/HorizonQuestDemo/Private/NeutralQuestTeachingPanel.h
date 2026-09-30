#pragma once

#include "CoreMinimal.h"

class SWidget;
class SWindow;
class UWorld;

// Opt-in Demo projection and controls. Quest transitions belong to the teaching session.
class FNeutralQuestTeachingPanel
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
    static FString GetStatus(UWorld* World);
#endif
};
