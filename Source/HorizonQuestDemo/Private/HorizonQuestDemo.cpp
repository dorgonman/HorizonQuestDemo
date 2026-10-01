// Copyright Epic Games, Inc. All Rights Reserved.

#include "HorizonQuestDemo.h"
#include "NeutralQuestTeachingSession.h"
#include "NeutralQuestTeachingPanel.h"
#include "NeutralQuestDiagnosticPanel.h"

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
        TeachingPanelCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("HorizonQuestDemo.TeachingPanel"),
            TEXT("Show or close the original three neutral examples in the loaded Demo game/PIE map."),
            FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FNeutralQuestTeachingPanel::RunConsole),
            ECVF_Default);
        DiagnosticPanelCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("HorizonQuestDemo.ExplainWhy"),
            TEXT("Show or close cached quest eligibility diagnostics in the loaded Demo game/PIE map."),
            FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FNeutralQuestDiagnosticPanel::RunConsole),
            ECVF_Default);
    }

    virtual void ShutdownModule() override
    {
        FNeutralQuestTeachingSession::Shutdown();
        if (DiagnosticPanelCommand)
        {
            IConsoleManager::Get().UnregisterConsoleObject(DiagnosticPanelCommand);
            DiagnosticPanelCommand = nullptr;
        }
        if (TeachingPanelCommand)
        {
            IConsoleManager::Get().UnregisterConsoleObject(TeachingPanelCommand);
            TeachingPanelCommand = nullptr;
        }
        if (TeachingCommand)
        {
            IConsoleManager::Get().UnregisterConsoleObject(TeachingCommand);
            TeachingCommand = nullptr;
        }
        FDefaultGameModuleImpl::ShutdownModule();
    }

private:
    IConsoleObject* TeachingCommand = nullptr;
    IConsoleObject* TeachingPanelCommand = nullptr;
    IConsoleObject* DiagnosticPanelCommand = nullptr;
};

IMPLEMENT_PRIMARY_GAME_MODULE(FHorizonQuestDemoModule, HorizonQuestDemo, "HorizonQuestDemo");
