#include "Test/HorizonQuestDemoDiagnosticUITestTypes.h"

#include "NeutralQuestHost.h"
#include "UObject/UnrealType.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
namespace HorizonQuestDemoDiagnosticUITests
{
static FRequirementObservation* ActiveObservation = nullptr;

int32 FRequirementObservation::TotalChecks() const
{
    int32 Count = 0;
    for (const auto& Pair : CheckCalls) { Count += Pair.Value; }
    return Count;
}

int32 FRequirementObservation::TotalDisplays() const
{
    int32 Count = 0;
    for (const auto& Pair : DisplayCalls) { Count += Pair.Value; }
    return Count;
}

FScopedRequirementObservation::FScopedRequirementObservation(FRequirementObservation& Observation)
    : Previous(ActiveObservation)
{
    ActiveObservation = &Observation;
}

FScopedRequirementObservation::~FScopedRequirementObservation()
{
    ActiveObservation = Previous;
}
}
#endif

void UHorizonQuestDemoDiagnosticUIRequirementA::ProcessEvent(UFunction* Function, void* Parameters)
{
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
    using namespace HorizonQuestDemoDiagnosticUITests;
    if (ActiveObservation && Function->GetFName() == TEXT("BP_CheckRequirement"))
    {
        ++ActiveObservation->CheckCalls.FindOrAdd(GetClass());
        const auto* ContextProperty = FindFProperty<FObjectPropertyBase>(Function, TEXT("InQuestContext"));
        auto* Return = FindFProperty<FBoolProperty>(Function, TEXT("ReturnValue"));
        check(ContextProperty && Return);
        const auto* Context = Cast<UHorizonQuestDemoNeutralContext>(
            ContextProperty->GetObjectPropertyValue_InContainer(Parameters));
        Return->SetPropertyValue_InContainer(Parameters, Context && Context->IsCurrentConditionSatisfied());
        return;
    }
    if (ActiveObservation && Function->GetFName() == TEXT("BP_GetDisplayText"))
    {
        ++ActiveObservation->DisplayCalls.FindOrAdd(GetClass());
        ActiveObservation->LastDisplayClass = GetClass();
        const auto* Quest = FindFProperty<FStructProperty>(Function, TEXT("InQuestInfo"));
        const auto* Data = FindFProperty<FStructProperty>(Function, TEXT("InRequirementData"));
        auto* Return = FindFProperty<FTextProperty>(Function, TEXT("ReturnValue"));
        check(Quest && Data && Return);
        ActiveObservation->LastDisplayQuest = *Quest->ContainerPtrToValuePtr<FHorizonQuestInfo>(Parameters);
        ActiveObservation->LastDisplayData =
            *Data->ContainerPtrToValuePtr<FHorizonQuestRequirementTableData>(Parameters);
        const FString Text = FString::Printf(TEXT("Observed presentation: %s / %.1f"),
            *ActiveObservation->LastDisplayData.ItemId.RowName.ToString(), ActiveObservation->LastDisplayData.Amount);
        Return->SetPropertyValue_InContainer(Parameters, FText::FromString(Text));
        return;
    }
#endif
    Super::ProcessEvent(Function, Parameters);
}
