#pragma once

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Editor.h"
#include "Engine/Engine.h"
#include "LevelEditor.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

// The accepted installed-Engine PIE start route, shared by lifecycle and real-input tests.
namespace HorizonQuestTeachingPIE
{
inline const FString Map(TEXT("/Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap"));

inline void StartOwnedPIE()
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
    // Do not queue PIE behind the map fixture's blocking completion predicate.
    GEditor->StartQueuedPlaySessionRequest();
}

inline UWorld* TeachingWorld()
{
    if (!GEngine) return nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (World && (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) &&
            UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) == Map)
        {
            return World;
        }
    }
    return nullptr;
}

inline UWorld* CreateSecondaryTeachingWorld()
{
    if (!GEngine) return nullptr;
    // An initialized Game-world isolation control, not a second loaded asset or network peer.
    UPackage* Package = CreatePackage(TEXT("/Game/_HorizonQuestDemo/Map/UEDPIE_99_HorizonQuestDemoMap"));
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("HorizonQuestDemoMap"), Package);
    if (!World) return nullptr;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    World->InitializeActorsForPlay(FURL());
    return World;
}

inline void DestroySecondaryTeachingWorld(UWorld* World)
{
    if (!World) return;
    GEngine->ShutdownWorldNetDriver(World);
    World->DestroyWorld(true);
    World->SetPhysicsScene(nullptr);
    GEngine->DestroyWorldContext(World);
    World->RemoveFromRoot();
}
}

#endif
