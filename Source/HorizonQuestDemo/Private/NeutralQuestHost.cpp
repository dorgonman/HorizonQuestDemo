#include "NeutralQuestHost.h"

#include "HorizonQuestManagerComponent.h"

void UHorizonQuestDemoNeutralContext::TriggerQuest_Implementation(APlayerController* InPlayerController)
{
    // The neutral example uses explicit host actions instead of a content trigger.
}

void UHorizonQuestDemoNeutralContext::RecordInteraction()
{
    if (!bInteractionRecorded)
    {
        bInteractionRecorded = true;
        FactsChanged.Broadcast();
    }
}

void UHorizonQuestDemoNeutralContext::SetProviderState(bool bInReady, bool bInSatisfied)
{
    if (bProviderReady != bInReady || bConditionSatisfied != bInSatisfied)
    {
        bProviderReady = bInReady;
        bConditionSatisfied = bInSatisfied;
        FactsChanged.Broadcast();
    }
}

TScriptInterface<IHorizonQuestContextInterface> UHorizonQuestDemoNeutralContext::AsQuestContext()
{
    TScriptInterface<IHorizonQuestContextInterface> Result;
    Result.SetObject(this);
    Result.SetInterface(this);
    return Result;
}

bool UHorizonQuestDemoLatchedRequirement::CheckRequirement(AActor* InOwner,
    const FHorizonQuestInfo& InQuestInfo, TScriptInterface<IHorizonQuestContextInterface> InQuestContext,
    const FHorizonQuestRequirementTableData& InRequirementData)
{
    const auto* HostContext = Cast<UHorizonQuestDemoNeutralContext>(InQuestContext.GetObject());
    return HostContext && HostContext->HasRecordedInteraction();
}

bool UHorizonQuestDemoContinuousRequirement::CheckRequirement(AActor* InOwner,
    const FHorizonQuestInfo& InQuestInfo, TScriptInterface<IHorizonQuestContextInterface> InQuestContext,
    const FHorizonQuestRequirementTableData& InRequirementData)
{
    const auto* HostContext = Cast<UHorizonQuestDemoNeutralContext>(InQuestContext.GetObject());
    return HostContext && HostContext->IsCurrentConditionSatisfied();
}

bool UHorizonQuestDemoCountingReward::ReceiveReward(AActor* InOwner,
    const FHorizonQuestInfo& InQuestInfo, TScriptInterface<IHorizonQuestContextInterface> InQuestContext,
    const FHorizonQuestRewardTableData& InRewardData)
{
    auto* HostContext = Cast<UHorizonQuestDemoNeutralContext>(InQuestContext.GetObject());
    if (!HostContext)
    {
        return false;
    }

    HostContext->RecordReward();
    return true;
}

bool UHorizonQuestDemoConditionObserver::Bind(UHorizonQuestManagerComponent* InManager,
    UHorizonQuestDemoNeutralContext* InContext, const FHorizonQuestInfo& InQuestInfo)
{
    if (!IsValid(InManager) || !IsValid(InContext) || InQuestInfo.QuestRowHandle.RowName.IsNone())
    {
        Unbind();
        return false;
    }

    if (Manager == InManager && Context == InContext &&
        QuestInfo.QuestRowHandle.RowName == InQuestInfo.QuestRowHandle.RowName &&
        QuestInfo.QuestRowHandle.DataTable == InQuestInfo.QuestRowHandle.DataTable &&
        FactsChangedHandle.IsValid())
    {
        return true;
    }

    Unbind();
    Manager = InManager;
    Context = InContext;
    QuestInfo = InQuestInfo;
    FactsChangedHandle = Context->OnFactsChanged().AddUObject(this, &UHorizonQuestDemoConditionObserver::HandleFactsChanged);
    AcceptedHandle = Manager->OnAcceptQuestEventNative.AddUObject(this,
        &UHorizonQuestDemoConditionObserver::HandleQuestAccepted);
    CompletedHandle = Manager->OnCompleteQuestEventNative.AddUObject(this,
        &UHorizonQuestDemoConditionObserver::HandleQuestCompleted);
    DroppedHandle = Manager->OnDropQuestEventNative.AddUObject(this,
        &UHorizonQuestDemoConditionObserver::HandleQuestDropped);
    Reevaluate();
    return true;
}

void UHorizonQuestDemoConditionObserver::Unbind()
{
    if (IsValid(Context) && FactsChangedHandle.IsValid())
    {
        Context->OnFactsChanged().Remove(FactsChangedHandle);
    }

    if (IsValid(Manager))
    {
        if (AcceptedHandle.IsValid())
        {
            Manager->OnAcceptQuestEventNative.Remove(AcceptedHandle);
        }
        if (CompletedHandle.IsValid())
        {
            Manager->OnCompleteQuestEventNative.Remove(CompletedHandle);
        }
        if (DroppedHandle.IsValid())
        {
            Manager->OnDropQuestEventNative.Remove(DroppedHandle);
        }
    }

    FactsChangedHandle.Reset();
    AcceptedHandle.Reset();
    CompletedHandle.Reset();
    DroppedHandle.Reset();
    Context = nullptr;
    Manager = nullptr;
    QuestInfo = FHorizonQuestInfo();
    bLastEligible = false;
}

bool UHorizonQuestDemoConditionObserver::Reevaluate()
{
    ++ReevaluationCount;
    bLastEligible = IsValid(Manager) && IsValid(Context) &&
        Manager->IsQuestCompletable(QuestInfo, Context->AsQuestContext());
    return bLastEligible;
}

void UHorizonQuestDemoConditionObserver::HandleFactsChanged()
{
    Reevaluate();
}

bool UHorizonQuestDemoConditionObserver::IsObservedQuest(const FHorizonQuestInfo& InQuestInfo) const
{
    // Manager state is keyed by row name; notifications may carry a row-only handle.
    return QuestInfo.QuestRowHandle.RowName == InQuestInfo.QuestRowHandle.RowName;
}

void UHorizonQuestDemoConditionObserver::HandleQuestAccepted(const FHorizonQuestInfo& InQuestInfo,
    TScriptInterface<IHorizonQuestContextInterface> InQuestContext)
{
    if (IsObservedQuest(InQuestInfo))
    {
        Reevaluate();
    }
}

void UHorizonQuestDemoConditionObserver::HandleQuestCompleted(const FHorizonQuestInfo& InQuestInfo,
    TScriptInterface<IHorizonQuestContextInterface> InQuestContext, bool bIsSuccess)
{
    if (IsObservedQuest(InQuestInfo))
    {
        Reevaluate();
    }
}

void UHorizonQuestDemoConditionObserver::HandleQuestDropped(const FHorizonQuestInfo& InQuestInfo)
{
    if (IsObservedQuest(InQuestInfo))
    {
        Reevaluate();
    }
}

void UHorizonQuestDemoConditionObserver::BeginDestroy()
{
    Unbind();
    Super::BeginDestroy();
}
