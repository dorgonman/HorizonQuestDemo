#include "NeutralQuestHandIn.h"

#include "HorizonQuestManagerComponent.h"
#include "NeutralQuestHost.h"
#include "Serialization/HorizonQuestArchive.h"

bool UHorizonQuestDemoHandIn::Bind(UHorizonQuestManagerComponent* InManager,
    UHorizonQuestDemoNeutralContext* InContext, const FHorizonQuestInfo& InQuestInfo)
{
    if (!IsValid(InManager) || !IsValid(InContext) || InQuestInfo.QuestRowHandle.RowName.IsNone())
    {
        Unbind();
        return false;
    }

    if (Manager == InManager && Context == InContext && IsObservedQuest(InQuestInfo) &&
        QuestInfo.QuestRowHandle.DataTable == InQuestInfo.QuestRowHandle.DataTable && AcceptedHandle.IsValid())
    {
        return true;
    }

    Unbind();
    Manager = InManager;
    Context = InContext;
    QuestInfo = InQuestInfo;
    AcceptedHandle = Manager->OnAcceptQuestEventNative.AddUObject(this, &UHorizonQuestDemoHandIn::HandleQuestAccepted);
    CompletedHandle = Manager->OnCompleteQuestEventNative.AddUObject(this, &UHorizonQuestDemoHandIn::HandleQuestCompleted);
    DroppedHandle = Manager->OnDropQuestEventNative.AddUObject(this, &UHorizonQuestDemoHandIn::HandleQuestDropped);
    if (Manager->IsQuestInProgress(QuestInfo))
    {
        BeginNewOperation();
    }
    return true;
}

void UHorizonQuestDemoHandIn::Unbind()
{
    InvalidateOperation();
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
    AcceptedHandle.Reset();
    CompletedHandle.Reset();
    DroppedHandle.Reset();
    Manager = nullptr;
    Context = nullptr;
    QuestInfo = FHorizonQuestInfo();
}

bool UHorizonQuestDemoHandIn::IsCurrentOperation(const FGuid& InToken) const
{
    return InToken.IsValid() && InToken == OperationToken && !bConsumed && !bInFlight &&
        IsValid(Manager) && IsValid(Context) && Manager->IsQuestInProgress(QuestInfo);
}

bool UHorizonQuestDemoHandIn::CanSubmit(const FGuid& InToken) const
{
    return IsCurrentOperation(InToken) && Manager->IsQuestCompletable(QuestInfo, Context->AsQuestContext());
}

bool UHorizonQuestDemoHandIn::Submit(const FGuid& InToken)
{
    if (!IsCurrentOperation(InToken))
    {
        return false;
    }

    // CompleteQuest may synchronously grant rewards and broadcast completion. Guard before entering it.
    bConsumed = true;
    bInFlight = true;
    const bool bCompleted = Manager->CompleteQuest(QuestInfo, Context->AsQuestContext(), true, false);
    if (OperationToken == InToken)
    {
        if (bCompleted || !IsValid(Manager) || !Manager->IsQuestInProgress(QuestInfo))
        {
            InvalidateOperation();
        }
        else
        {
            // A checked rejection is retryable only while this exact operation remains active.
            bConsumed = false;
            bInFlight = false;
        }
    }
    return bCompleted;
}

void UHorizonQuestDemoHandIn::CancelPendingHandIn()
{
    InvalidateOperation();
}

void UHorizonQuestDemoHandIn::ExpirePendingHandIn()
{
    InvalidateOperation();
}

bool UHorizonQuestDemoHandIn::SkipPresentation(const FGuid& InToken)
{
    if (!IsCurrentOperation(InToken))
    {
        return false;
    }
    PresentationSkipped.Broadcast(InToken);
    return true;
}

void UHorizonQuestDemoHandIn::RestoreArchive(const FHorizonQuestArchiveData& InArchive)
{
    InvalidateOperation();
    if (!IsValid(Manager))
    {
        return;
    }
    Manager->SetArchiveData(InArchive);
    if (Manager->IsQuestInProgress(QuestInfo))
    {
        BeginNewOperation();
    }
}

void UHorizonQuestDemoHandIn::BeginNewOperation()
{
    OperationToken = FGuid::NewGuid();
    bConsumed = false;
    bInFlight = false;
}

void UHorizonQuestDemoHandIn::InvalidateOperation()
{
    OperationToken.Invalidate();
    bConsumed = false;
    bInFlight = false;
}

bool UHorizonQuestDemoHandIn::IsObservedQuest(const FHorizonQuestInfo& InQuestInfo) const
{
    // The manager stores quest data by row name, and its public API accepts row-only info.
    return QuestInfo.QuestRowHandle.RowName == InQuestInfo.QuestRowHandle.RowName;
}

void UHorizonQuestDemoHandIn::HandleQuestAccepted(const FHorizonQuestInfo& InQuestInfo,
    TScriptInterface<IHorizonQuestContextInterface> InQuestContext)
{
    if (!IsObservedQuest(InQuestInfo))
    {
        return;
    }
    if (InQuestContext.GetObject() == Context && Manager->IsQuestInProgress(QuestInfo))
    {
        BeginNewOperation();
    }
    else
    {
        InvalidateOperation();
    }
}

void UHorizonQuestDemoHandIn::HandleQuestCompleted(const FHorizonQuestInfo& InQuestInfo,
    TScriptInterface<IHorizonQuestContextInterface> InQuestContext, bool bIsSuccess)
{
    // An earlier completion listener may already have reaccepted this repeatable row.
    // Its accept event issued the next token; the old completion must not erase it.
    if (IsObservedQuest(InQuestInfo) && !Manager->IsQuestInProgress(QuestInfo))
    {
        InvalidateOperation();
    }
}

void UHorizonQuestDemoHandIn::HandleQuestDropped(const FHorizonQuestInfo& InQuestInfo)
{
    if (IsObservedQuest(InQuestInfo))
    {
        InvalidateOperation();
    }
}

void UHorizonQuestDemoHandIn::BeginDestroy()
{
    Unbind();
    Super::BeginDestroy();
}
