#pragma once

#include "CoreMinimal.h"
#include "HorizonQuestType.h"
#include "NeutralQuestHandIn.generated.h"

class UHorizonQuestDemoNeutralContext;
class UHorizonQuestManagerComponent;
class IHorizonQuestContextInterface;
struct FHorizonQuestArchiveData;

DECLARE_MULTICAST_DELEGATE_OneParam(FHorizonQuestDemoPresentationSkipped, const FGuid&);

// Demo-owned hand-in boundary. A token identifies one accepted operation, not a quest row.
UCLASS()
class HORIZONQUESTDEMO_API UHorizonQuestDemoHandIn : public UObject
{
    GENERATED_BODY()

public:
    bool Bind(UHorizonQuestManagerComponent* InManager, UHorizonQuestDemoNeutralContext* InContext,
        const FHorizonQuestInfo& InQuestInfo);
    void Unbind();

    FGuid GetOperationToken() const { return OperationToken; }
    bool CanSubmit(const FGuid& InToken) const;
    bool Submit(const FGuid& InToken);

    // These end a pending host action; they do not change the plugin's quest state.
    void CancelPendingHandIn();
    void ExpirePendingHandIn();
    bool SkipPresentation(const FGuid& InToken);
    FHorizonQuestDemoPresentationSkipped& OnPresentationSkipped() { return PresentationSkipped; }

    // SetArchiveData has no notification. All host restores must pass through this boundary.
    void RestoreArchive(const FHorizonQuestArchiveData& InArchive);

    virtual void BeginDestroy() override;

private:
    void BeginNewOperation();
    void InvalidateOperation();
    bool IsCurrentOperation(const FGuid& InToken) const;
    bool IsObservedQuest(const FHorizonQuestInfo& InQuestInfo) const;
    void HandleQuestAccepted(const FHorizonQuestInfo& InQuestInfo,
        TScriptInterface<IHorizonQuestContextInterface> InQuestContext);
    void HandleQuestCompleted(const FHorizonQuestInfo& InQuestInfo,
        TScriptInterface<IHorizonQuestContextInterface> InQuestContext, bool bIsSuccess);
    void HandleQuestDropped(const FHorizonQuestInfo& InQuestInfo);

    UPROPERTY(Transient)
    TObjectPtr<UHorizonQuestManagerComponent> Manager = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UHorizonQuestDemoNeutralContext> Context = nullptr;

    UPROPERTY(Transient)
    FHorizonQuestInfo QuestInfo;

    FDelegateHandle AcceptedHandle;
    FDelegateHandle CompletedHandle;
    FDelegateHandle DroppedHandle;
    FGuid OperationToken;
    bool bConsumed = false;
    bool bInFlight = false;
    FHorizonQuestDemoPresentationSkipped PresentationSkipped;
};
