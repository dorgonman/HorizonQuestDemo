#pragma once

#include "NeutralQuestHost.h"

#include "Engine/DataTable.h"
#include "Graph/HorizonQuestGraph.h"
#include "Graph/HorizonQuestGraphNode.h"
#include "HorizonQuestManagerComponent.h"
#include "UObject/StrongObjectPtr.h"

// Transient neutral content shared by the operator example and existing automation fixtures.
struct FNeutralQuestHostModel
{
    static const FName ParentId;
    static const FName StepId;
    static const FName PrerequisiteId;
    static const FName OptionalId;

    TStrongObjectPtr<UDataTable> Table;
    TStrongObjectPtr<UHorizonQuestGraph> RootGraph;
    TStrongObjectPtr<UHorizonQuestGraph> StepGraph;
    TStrongObjectPtr<UHorizonQuestManagerComponent> Manager;
    TStrongObjectPtr<UHorizonQuestDemoNeutralContext> Context;
    FHorizonQuestInfo ParentInfo;
    FHorizonQuestInfo StepInfo;
    FHorizonQuestInfo PrerequisiteInfo;
    FHorizonQuestInfo OptionalInfo;

    FNeutralQuestHostModel()
        : Table(NewObject<UDataTable>())
        , RootGraph(NewObject<UHorizonQuestGraph>())
        , StepGraph(NewObject<UHorizonQuestGraph>())
        , Manager(NewObject<UHorizonQuestManagerComponent>())
        , Context(NewObject<UHorizonQuestDemoNeutralContext>())
        , ParentInfo(ParentId)
        , StepInfo(StepId)
    {
        Table->RowStruct = FHorizonQuestTableRow::StaticStruct();

        FHorizonQuestTableRow ParentRow;
        Table->AddRow(ParentId, ParentRow);

        FHorizonQuestTableRow StepRow;
        StepRow.bRepeatable = true;
        StepRow.MaxRepeatableNum = 0;
        StepRow.CompleteRequirements.Add(UHorizonQuestDemoLatchedRequirement::StaticClass(),
            FHorizonQuestRequirementTableData());
        StepRow.CompleteRequirements.Add(UHorizonQuestDemoContinuousRequirement::StaticClass(),
            FHorizonQuestRequirementTableData());
        StepRow.SuccessRewards.Add(UHorizonQuestDemoCountingReward::StaticClass(),
            FHorizonQuestRewardTableData());
        Table->AddRow(StepId, StepRow);

        RootGraph->QuestDataTable = Table.Get();
        StepGraph->QuestDataTable = Table.Get();
        StepGraph->SuperQuestDataTable = Table.Get();
        StepGraph->SuperQuestRowName = ParentId;

        auto* ParentNode = NewObject<UHorizonQuestGraphNode>(RootGraph.Get());
        ParentNode->Graph = RootGraph.Get();
        ParentNode->QuestRowName = ParentId;
        ParentNode->QuestGraph_NodeStep = StepGraph.Get();
        RootGraph->AddGraphNode(ParentNode);

        auto* StepNode = NewObject<UHorizonQuestGraphNode>(StepGraph.Get());
        StepNode->Graph = StepGraph.Get();
        StepNode->QuestRowName = StepId;
        StepGraph->AddGraphNode(StepNode);

        ParentInfo.QuestRowHandle.DataTable = Table.Get();
        StepInfo.QuestRowHandle.DataTable = Table.Get();
        Manager->SetQuestGraph(RootGraph.Get());
    }

    TScriptInterface<IHorizonQuestContextInterface> QuestContext()
    {
        return Context->AsQuestContext();
    }

    bool Activate()
    {
        return Manager->AcceptQuest(ParentInfo, QuestContext(), false);
    }

    // Content configuration only; all operator transitions still use checked manager APIs.
    void ConfigureDependencyOptional();
    void ConfigureFiniteRepeat();
    void ConfigureDiagnosticContext();
};
