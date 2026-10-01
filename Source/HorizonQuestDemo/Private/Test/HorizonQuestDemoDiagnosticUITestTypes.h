#pragma once

#include "CoreMinimal.h"
#include "HorizonQuestRequirement.h"
#include "HorizonQuestDemoDiagnosticUITestTypes.generated.h"

// Private reflected fixtures; mutable observations live in the test's external scoped recorder.
UCLASS(NotBlueprintable)
class UHorizonQuestDemoDiagnosticUIRequirementA : public UHorizonQuestRequirement
{
    GENERATED_BODY()
public:
    virtual void ProcessEvent(UFunction* Function, void* Parameters) override;
};

UCLASS(NotBlueprintable)
class UHorizonQuestDemoDiagnosticUIRequirementB : public UHorizonQuestDemoDiagnosticUIRequirementA
{
    GENERATED_BODY()
};

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
namespace HorizonQuestDemoDiagnosticUITests
{
struct FRequirementObservation
{
    TMap<const UClass*, int32> CheckCalls;
    TMap<const UClass*, int32> DisplayCalls;
    FHorizonQuestInfo LastDisplayQuest;
    FHorizonQuestRequirementTableData LastDisplayData;
    const UClass* LastDisplayClass = nullptr;
    int32 TotalChecks() const;
    int32 TotalDisplays() const;
};

class FScopedRequirementObservation
{
public:
    explicit FScopedRequirementObservation(FRequirementObservation& Observation);
    ~FScopedRequirementObservation();
    FScopedRequirementObservation(const FScopedRequirementObservation&) = delete;
    FScopedRequirementObservation& operator=(const FScopedRequirementObservation&) = delete;
private:
    FRequirementObservation* Previous;
};
}
#endif
