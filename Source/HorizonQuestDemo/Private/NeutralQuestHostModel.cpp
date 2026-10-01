#include "NeutralQuestHostModel.h"

#include "Graph/HorizonQuestGraphEdge.h"

const FName FNeutralQuestHostModel::ParentId(TEXT("NeutralParent"));
const FName FNeutralQuestHostModel::StepId(TEXT("NeutralStep"));
const FName FNeutralQuestHostModel::PrerequisiteId(TEXT("NeutralPrerequisite"));
const FName FNeutralQuestHostModel::OptionalId(TEXT("NeutralOptional"));

void FNeutralQuestHostModel::ConfigureDependencyOptional()
{
    FHorizonQuestTableRow StepRow = *Table->FindRow<FHorizonQuestTableRow>(StepId, TEXT("Teaching"));
    StepRow.bRepeatable = false;
    Table->AddRow(StepId, StepRow);

    // Optional success is not required for the parent. The required prerequisite still is.
    StepGraph->RequiredOptionalQuestSucessCount = 0;
    Table->AddRow(PrerequisiteId, FHorizonQuestTableRow());
    Table->AddRow(OptionalId, FHorizonQuestTableRow());
    PrerequisiteInfo = FHorizonQuestInfo(PrerequisiteId);
    PrerequisiteInfo.QuestRowHandle.DataTable = Table.Get();
    OptionalInfo = FHorizonQuestInfo(OptionalId);
    OptionalInfo.QuestRowHandle.DataTable = Table.Get();

    auto* PrerequisiteNode = NewObject<UHorizonQuestGraphNode>(StepGraph.Get());
    PrerequisiteNode->Graph = StepGraph.Get();
    PrerequisiteNode->QuestRowName = PrerequisiteId;
    StepGraph->AddGraphNode(PrerequisiteNode);
    auto* OptionalNode = NewObject<UHorizonQuestGraphNode>(StepGraph.Get());
    OptionalNode->Graph = StepGraph.Get();
    OptionalNode->QuestRowName = OptionalId;
    OptionalNode->bOptional = true;
    StepGraph->AddGraphNode(OptionalNode);

    auto* StepNode = StepGraph->GetQuestGraphNode(StepId);
    auto* Edge = NewObject<UHorizonQuestGraphEdge>(StepGraph.Get());
    Edge->Graph = StepGraph.Get();
    Edge->StartNode = PrerequisiteNode;
    Edge->EndNode = StepNode;
    Edge->DependencyType = EHorizonQuestNodeDependencyType::AcceptQuest;
    PrerequisiteNode->ChildrenNodes.Add(StepNode);
    PrerequisiteNode->OutcomingEdges.Add(StepNode, Edge);
    StepNode->ParentNodes.Add(PrerequisiteNode);
    StepNode->IncomingEdges.Add(PrerequisiteNode, Edge);
}

void FNeutralQuestHostModel::ConfigureFiniteRepeat()
{
    FHorizonQuestTableRow StepRow = *Table->FindRow<FHorizonQuestTableRow>(StepId, TEXT("Teaching"));
    StepRow.bRepeatable = true;
    StepRow.MaxRepeatableNum = 2;
    // This example deliberately rewards both terminal outcomes; rejection is not an outcome.
    StepRow.FailRewards.Add(UHorizonQuestDemoCountingReward::StaticClass(), FHorizonQuestRewardTableData());
    Table->AddRow(StepId, StepRow);
    StepGraph->SuperQuestRowName = NAME_None;
    Manager->SetQuestGraph(StepGraph.Get());
}

void FNeutralQuestHostModel::ConfigureDiagnosticContext()
{
    // Authored transient content only. The manager retains its existing package-name context policy.
    const FSoftClassPath ExpectedContext(UHorizonQuestDemoNeutralContext::StaticClass());
    for (const FName RowName : { ParentId, StepId })
    {
        FHorizonQuestTableRow Row = *Table->FindRow<FHorizonQuestTableRow>(RowName, TEXT("Diagnostics"));
        Row.QuestContexts_AcceptedFrom.Add(ExpectedContext);
        Row.QuestContexts_CompletedBy.Add(ExpectedContext);
        Table->AddRow(RowName, Row);
    }
}
