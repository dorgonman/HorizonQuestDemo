#pragma once

#include "CoreMinimal.h"
#include "HorizonQuestRequirement.h"
#include "HorizonQuestReward.h"
#include "Interface/HorizonQuestContextInterface.h"
#include "NeutralQuestHost.generated.h"

class UHorizonQuestManagerComponent;

DECLARE_MULTICAST_DELEGATE(FHorizonQuestDemoFactsChanged);

// Demo-owned facts. Requirement and reward CDOs must never store mutable host state.
UCLASS(BlueprintType)
class HORIZONQUESTDEMO_API UHorizonQuestDemoNeutralContext : public UObject, public IHorizonQuestContextInterface
{
    GENERATED_BODY()

public:
    virtual void TriggerQuest_Implementation(APlayerController* InPlayerController) override;

    UFUNCTION(BlueprintCallable, Category = "HorizonQuestDemo|Neutral Quest")
    void RecordInteraction();

    UFUNCTION(BlueprintCallable, Category = "HorizonQuestDemo|Neutral Quest")
    void SetProviderState(bool bInReady, bool bInSatisfied);

    UFUNCTION(BlueprintPure, Category = "HorizonQuestDemo|Neutral Quest")
    bool HasRecordedInteraction() const { return bInteractionRecorded; }

    UFUNCTION(BlueprintPure, Category = "HorizonQuestDemo|Neutral Quest")
    bool IsCurrentConditionSatisfied() const { return bProviderReady && bConditionSatisfied; }

    // Demo-only read projection for the teaching panel; not a plugin or Blueprint API.
    bool IsProviderAvailable() const { return bProviderReady; }

    UFUNCTION(BlueprintPure, Category = "HorizonQuestDemo|Neutral Quest")
    int32 GetRewardCount() const { return RewardCount; }

    void RecordReward() { ++RewardCount; }
    FHorizonQuestDemoFactsChanged& OnFactsChanged() { return FactsChanged; }
    TScriptInterface<IHorizonQuestContextInterface> AsQuestContext();

private:
    UPROPERTY(Transient)
    bool bInteractionRecorded = false;

    UPROPERTY(Transient)
    bool bProviderReady = false;

    UPROPERTY(Transient)
    bool bConditionSatisfied = false;

    UPROPERTY(Transient)
    int32 RewardCount = 0;

    FHorizonQuestDemoFactsChanged FactsChanged;
};

UCLASS()
class HORIZONQUESTDEMO_API UHorizonQuestDemoLatchedRequirement : public UHorizonQuestRequirement
{
    GENERATED_BODY()

public:
    virtual bool CheckRequirement(AActor* InOwner, const FHorizonQuestInfo& InQuestInfo,
        TScriptInterface<IHorizonQuestContextInterface> InQuestContext,
        const FHorizonQuestRequirementTableData& InRequirementData) override;
};

UCLASS()
class HORIZONQUESTDEMO_API UHorizonQuestDemoContinuousRequirement : public UHorizonQuestRequirement
{
    GENERATED_BODY()

public:
    virtual bool CheckRequirement(AActor* InOwner, const FHorizonQuestInfo& InQuestInfo,
        TScriptInterface<IHorizonQuestContextInterface> InQuestContext,
        const FHorizonQuestRequirementTableData& InRequirementData) override;
};

UCLASS()
class HORIZONQUESTDEMO_API UHorizonQuestDemoCountingReward : public UHorizonQuestReward
{
    GENERATED_BODY()

public:
    virtual bool ReceiveReward(AActor* InOwner, const FHorizonQuestInfo& InQuestInfo,
        TScriptInterface<IHorizonQuestContextInterface> InQuestContext,
        const FHorizonQuestRewardTableData& InRewardData) override;
};

// A small host subscription: fact changes trigger a read, never a quest transition.
UCLASS()
class HORIZONQUESTDEMO_API UHorizonQuestDemoConditionObserver : public UObject
{
    GENERATED_BODY()

public:
    bool Bind(UHorizonQuestManagerComponent* InManager, UHorizonQuestDemoNeutralContext* InContext,
        const FHorizonQuestInfo& InQuestInfo);
    void Unbind();
    bool Reevaluate();
    // The host calls this after SetArchiveData, which has no notification hook.
    bool RefreshAfterRestore() { return Reevaluate(); }
    bool WasLastEligible() const { return bLastEligible; }
    int32 GetReevaluationCount() const { return ReevaluationCount; }

    virtual void BeginDestroy() override;

private:
    void HandleFactsChanged();
    void HandleQuestAccepted(const FHorizonQuestInfo& InQuestInfo,
        TScriptInterface<IHorizonQuestContextInterface> InQuestContext);
    void HandleQuestCompleted(const FHorizonQuestInfo& InQuestInfo,
        TScriptInterface<IHorizonQuestContextInterface> InQuestContext, bool bIsSuccess);
    void HandleQuestDropped(const FHorizonQuestInfo& InQuestInfo);
    bool IsObservedQuest(const FHorizonQuestInfo& InQuestInfo) const;

    UPROPERTY(Transient)
    TObjectPtr<UHorizonQuestManagerComponent> Manager = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UHorizonQuestDemoNeutralContext> Context = nullptr;

    UPROPERTY(Transient)
    FHorizonQuestInfo QuestInfo;

    FDelegateHandle FactsChangedHandle;
    FDelegateHandle AcceptedHandle;
    FDelegateHandle CompletedHandle;
    FDelegateHandle DroppedHandle;
    bool bLastEligible = false;
    int32 ReevaluationCount = 0;
};
