// Copyright Epic Games, Inc. All Rights Reserved.

#include "HorizonQuestDemo.h"
#include "NeutralQuestTeachingSession.h"

#include "HAL/IConsoleManager.h"
#include "Modules/ModuleManager.h"

class FHorizonQuestDemoModule : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
        TeachingCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("HorizonQuestDemo.Teaching"),
            TEXT("Operate a neutral quest example in the loaded Demo map; use without arguments for help."),
            FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FNeutralQuestTeachingSession::RunConsole),
            ECVF_Default);
    }

    virtual void ShutdownModule() override
    {
        FNeutralQuestTeachingSession::Shutdown();
        if (TeachingCommand)
        {
            IConsoleManager::Get().UnregisterConsoleObject(TeachingCommand);
            TeachingCommand = nullptr;
        }
        FDefaultGameModuleImpl::ShutdownModule();
    }

private:
    IConsoleObject* TeachingCommand = nullptr;
};

IMPLEMENT_PRIMARY_GAME_MODULE(FHorizonQuestDemoModule, HorizonQuestDemo, "HorizonQuestDemo");
