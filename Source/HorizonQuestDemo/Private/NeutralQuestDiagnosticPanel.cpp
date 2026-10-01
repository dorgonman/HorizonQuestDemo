#include "NeutralQuestDiagnosticPanel.h"

#include "NeutralQuestTeachingSession.h"
#include "HorizonQuestCharacter.h"
#include "HorizonQuestLibrary.h"
#include "HorizonQuestRequirement.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Layout/WidgetPath.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogNeutralQuestDiagnosticPanel, Log, All);

namespace
{
FString Bounded(const FString& Value, int32 Limit = 256)
{
    return Value.Len() <= Limit ? Value : Value.Left(Limit) + TEXT("...");
}

template <typename T>
FString EnumName(T Value)
{
    return StaticEnum<T>()->GetNameStringByValue(static_cast<int64>(Value));
}

FString DiagnosticText(const FHorizonQuestEligibilityDiagnostic& Diagnostic)
{
    FString Text = FString::Printf(TEXT("phase=%s | category=%s | reason=%s (stable ID=%d)\n")
        TEXT("passed=%d | details_supported=%d\n"),
        *EnumName(Diagnostic.Phase), *EnumName(Diagnostic.Category), *EnumName(Diagnostic.Reason),
        static_cast<int32>(Diagnostic.Reason), Diagnostic.Passed, Diagnostic.DetailsSupported);
    if (!Diagnostic.BlockingQuestInfo.QuestRowHandle.RowName.IsNone())
    {
        Text += TEXT("blocking_quest=") + Bounded(Diagnostic.BlockingQuestInfo.QuestRowHandle.RowName.ToString()) +
            TEXT("\n");
    }
    if (Diagnostic.HasCountContext)
    {
        Text += FString::Printf(TEXT("count: actual=%d | expected=%d\n"),
            Diagnostic.ActualCount, Diagnostic.ExpectedCount);
    }
    if (Diagnostic.Reason == EHorizonQuestEligibilityReason::ContextMismatch)
    {
        Text += TEXT("actual_context=") + Bounded(Diagnostic.ActualContext.ToString()) + TEXT("\n");
        const int32 Count = FMath::Min(Diagnostic.ExpectedContexts.Num(), 8);
        for (int32 Index = 0; Index < Count; ++Index)
        {
            Text += TEXT("expected_context=") + Bounded(Diagnostic.ExpectedContexts[Index].ToString()) + TEXT("\n");
        }
        if (Count < Diagnostic.ExpectedContexts.Num()) Text += TEXT("Additional expected contexts omitted.\n");
    }
    if (Diagnostic.FailingRequirement)
    {
        Text += TEXT("failing_requirement=") + Bounded(Diagnostic.FailingRequirement->GetPathName()) + TEXT("\n");
        Text += TEXT("requirement_quest=") +
            Bounded(Diagnostic.FailingRequirementQuestInfo.QuestRowHandle.RowName.ToString()) + TEXT("\n");
        Text += FString::Printf(TEXT("payload: amount=%g | item_row=%s | item_table=%s\n"),
            Diagnostic.RequirementData.Amount, *Bounded(Diagnostic.RequirementData.ItemId.RowName.ToString()),
            *Bounded(GetPathNameSafe(Diagnostic.RequirementData.ItemId.DataTable)));
        Text += TEXT("Payload semantics are Requirement-owned. Use Details for presentation only.\n");
    }
    return Text;
}

uint64 NextGeneration()
{
    static uint64 Value = 0;
    return ++Value;
}

class SNeutralQuestDiagnosticPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SNeutralQuestDiagnosticPanel) {}
        SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, World)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        World = Args._World;
        Generation = NextGeneration();
        SelectedRow = FNeutralQuestHostModel::StepId;
        ChildSlot
        [
            SNew(SBorder).Padding(14)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
                [SNew(STextBlock).Text(FText::FromString(TEXT("Explain Why: read-only quest diagnostics")))]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
                [SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(
                    TEXT("Select a quest or explicitly Refresh to query both phases. ")
                    TEXT("Switching phase renders cached data. Custom Requirement/query/presentation hooks can have ")
                    TEXT("authored side effects; diagnostics cannot ")
                    TEXT("enforce hook purity. The inspector never dispatches quest progression APIs.")))]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [QuestButton(TEXT("QuestParent"), TEXT("Parent"), FNeutralQuestHostModel::ParentId)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [QuestButton(TEXT("QuestStep"), TEXT("Step"), FNeutralQuestHostModel::StepId)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [QuestButton(TEXT("QuestPrerequisite"), TEXT("Prerequisite"),
                        FNeutralQuestHostModel::PrerequisiteId)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [QuestButton(TEXT("QuestOptional"), TEXT("Optional"),
                        FNeutralQuestHostModel::OptionalId)]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [Button(TEXT("PhaseAccept"), TEXT("Inspect Accept"), [this]()
                    {
                        Snapshot.SelectedPhase = EHorizonQuestEligibilityPhase::Accept;
                        Snapshot.RequirementDisplayText.Empty();
                        Render();
                    })]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [Button(TEXT("PhaseComplete"), TEXT("Inspect Complete"), [this]()
                    {
                        Snapshot.SelectedPhase = EHorizonQuestEligibilityPhase::Complete;
                        Snapshot.RequirementDisplayText.Empty();
                        Render();
                    })]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [Button(TEXT("Refresh"), TEXT("Refresh both phases"), [this]() { Refresh(); })]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [Button(TEXT("Details"), TEXT("Requirement details"), [this]() { ShowDetails(); })]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().Padding(2)
                    [SNew(STextBlock).Text(FText::FromString(TEXT("Query context (never a progression action):")))]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ContextButton(TEXT("ContextNeutral"), TEXT("Neutral"), ENeutralQuestDiagnosticContext::Neutral)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ContextButton(TEXT("ContextWrong"), TEXT("Wrong package"),
                        ENeutralQuestDiagnosticContext::Wrong)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ContextButton(TEXT("ContextNone"), TEXT("No context"), ENeutralQuestDiagnosticContext::None)]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 6)
                [SAssignNew(SummaryText, STextBlock).AutoWrapText(true)]
                + SVerticalBox::Slot().FillHeight(1).Padding(0, 0, 0, 6)
                [
                    SNew(SScrollBox)
                    + SScrollBox::Slot()
                    [SAssignNew(MetadataText, STextBlock).AutoWrapText(true)]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 6)
                [SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(
                    TEXT("Neutral sample actions below MUTATE the example through TeachingSession.Perform ")
                    TEXT("using its real neutral context, then explicitly refresh. ")
                    TEXT("These are not force/debug operations.")))]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ExampleButton(TEXT("ExampleRequirement"), TEXT("Reset Requirement example"),
                        ENeutralQuestTeachingAction::ResetHandIn)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ExampleButton(TEXT("ExampleDependency"), TEXT("Reset dependency example"),
                        ENeutralQuestTeachingAction::ResetDependencyOptional)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ExampleButton(TEXT("ExampleContext"), TEXT("Reset context example"),
                        ENeutralQuestTeachingAction::ResetContextInspection)]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("ActionAccept"), TEXT("Accept parent"), ENeutralQuestTeachingAction::Accept)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("ActionAcceptStep"), TEXT("Accept dependent step"),
                        ENeutralQuestTeachingAction::AcceptStep)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("ActionPrerequisite"), TEXT("Complete prerequisite"),
                        ENeutralQuestTeachingAction::CompletePrerequisite)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("ActionOptional"), TEXT("Complete optional"),
                        ENeutralQuestTeachingAction::CompleteOptional)]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("ActionCollect"), TEXT("Collect one"), ENeutralQuestTeachingAction::Collect)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("ActionHandIn"), TEXT("Explicit hand-in"), ENeutralQuestTeachingAction::Submit)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [Button(TEXT("Close"), TEXT("Close inspector (Esc)"), [this]()
                    {
                        FNeutralQuestDiagnosticPanel::CloseWorld(World.Get());
                    })]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 6)
                [SAssignNew(ActionText, STextBlock).AutoWrapText(true)]
            ]
        ];
        Refresh();
    }

    virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
    {
        if (bOpen && Event.GetKey() == EKeys::Escape)
        {
            FNeutralQuestDiagnosticPanel::CloseWorld(World.Get());
            return FReply::Handled();
        }
        return SCompoundWidget::OnKeyDown(Geometry, Event);
    }

    void Deactivate()
    {
        bOpen = false;
        for (const TPair<FName, TSharedPtr<SWidget>>& Control : Controls)
        {
            if (Control.Value) Control.Value->SetEnabled(false);
        }
        if (AHorizonQuestCharacter* Actor = WrongContext.Get())
        {
            if (Actor->GetWorld() == World.Get()) Actor->Destroy();
        }
        WrongContext.Reset();
        CachedManager.Reset();
        CachedContext.Reset();
        Snapshot = FNeutralQuestDiagnosticSnapshot();
    }

    TSharedPtr<SWidget> GetControl(FName Name) const
    {
        const TSharedPtr<SWidget>* Found = Controls.Find(Name);
        return Found ? *Found : nullptr;
    }

    const FNeutralQuestDiagnosticSnapshot& GetSnapshot() const { return Snapshot; }
    uint64 GetGeneration() const { return Generation; }
    uint32 GetRefreshCount() const { return RefreshCount; }
    FString GetStatus() const
    {
        return SummaryText->GetText().ToString() + TEXT("\n") + MetadataText->GetText().ToString();
    }

private:
    TSharedRef<SWidget> Button(FName Name, const TCHAR* Label, TFunction<void()> Operation)
    {
        const TWeakPtr<SNeutralQuestDiagnosticPanel> WeakThis = SharedThis(this);
        TSharedRef<SButton> Control = SNew(SButton).HAlign(HAlign_Center)
            .OnClicked_Lambda([WeakThis, Operation = MoveTemp(Operation)]()
            {
                const TSharedPtr<SNeutralQuestDiagnosticPanel> Panel = WeakThis.Pin();
                if (Panel && Panel->bOpen) Operation();
                return FReply::Handled();
            })
            [SNew(STextBlock).Text(FText::FromString(Label))];
        Controls.Add(Name, Control);
        return Control;
    }

    TSharedRef<SWidget> QuestButton(FName Name, const TCHAR* Label, FName Row)
    {
        return Button(Name, Label, [this, Row]() { SelectedRow = Row; Refresh(); });
    }

    TSharedRef<SWidget> ContextButton(FName Name, const TCHAR* Label, ENeutralQuestDiagnosticContext Mode)
    {
        return Button(Name, Label, [this, Mode]() { Snapshot.ContextMode = Mode; Refresh(); });
    }

    TSharedRef<SWidget> ActionButton(FName Name, const TCHAR* Label, ENeutralQuestTeachingAction Action)
    {
        return Button(Name, Label, [this, Action, Name]() { Execute(Action, Name.ToString()); });
    }

    TSharedRef<SWidget> ExampleButton(FName Name, const TCHAR* Label, ENeutralQuestTeachingAction Action)
    {
        return Button(Name, Label, [this, Action, Name]()
        {
            SelectedRow = FNeutralQuestHostModel::StepId;
            Snapshot.ContextMode = ENeutralQuestDiagnosticContext::Neutral;
            Execute(Action, Name.ToString());
        });
    }

    void Execute(ENeutralQuestTeachingAction Action, const FString& Label)
    {
        FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::Find(World.Get());
        if (!Session) return;
        const bool bAccepted = Session->Perform(Action);
        ActionText->SetText(FText::FromString(Label + (bAccepted ? TEXT(": accepted") : TEXT(": rejected"))));
        Refresh();
    }

    TScriptInterface<IHorizonQuestContextInterface> QueryContext(const FNeutralQuestHostModel& Model)
    {
        if (Snapshot.ContextMode == ENeutralQuestDiagnosticContext::Neutral) return Model.Context->AsQuestContext();
        TScriptInterface<IHorizonQuestContextInterface> Context;
        if (Snapshot.ContextMode == ENeutralQuestDiagnosticContext::Wrong)
        {
            UWorld* CurrentWorld = World.Get();
            if (!WrongContext.IsValid() && CurrentWorld)
            {
                FActorSpawnParameters Parameters;
                Parameters.ObjectFlags |= RF_Transient;
                Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                AHorizonQuestCharacter* Actor = CurrentWorld->SpawnActor<AHorizonQuestCharacter>(
                    AHorizonQuestCharacter::StaticClass(), FTransform(FVector(1000000, 1000000, 1000000)),
                    Parameters);
                if (Actor)
                {
                    Actor->SetActorHiddenInGame(true);
                    Actor->SetActorEnableCollision(false);
                    Actor->SetActorTickEnabled(false);
                    WrongContext = Actor;
                }
            }
            Context.SetObject(WrongContext.Get());
            Context.SetInterface(Cast<IHorizonQuestContextInterface>(WrongContext.Get()));
        }
        return Context;
    }

    void Refresh()
    {
        if (!bOpen) return;
        const FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::Find(World.Get());
        const FNeutralQuestHostModel* Model = Session ? Session->GetModel() : nullptr;
        if (!Model)
        {
            Snapshot = FNeutralQuestDiagnosticSnapshot();
            SummaryText->SetText(FText::FromString(
                TEXT("Teaching world/session unavailable; reopen in a loaded map.")));
            MetadataText->SetText(FText::GetEmpty());
            CachedManager.Reset();
            CachedContext.Reset();
            return;
        }
        // Enumerate the existing content identities, not a second eligibility evaluator.
        const bool bHasPrerequisite = !Model->PrerequisiteInfo.QuestRowHandle.IsNull();
        const bool bHasOptional = !Model->OptionalInfo.QuestRowHandle.IsNull();
        Controls[TEXT("QuestPrerequisite")]->SetEnabled(bHasPrerequisite);
        Controls[TEXT("QuestOptional")]->SetEnabled(bHasOptional);
        if ((!bHasPrerequisite && SelectedRow == FNeutralQuestHostModel::PrerequisiteId) ||
            (!bHasOptional && SelectedRow == FNeutralQuestHostModel::OptionalId))
        {
            SelectedRow = FNeutralQuestHostModel::StepId;
        }
        Snapshot.SelectedQuest = FHorizonQuestInfo(SelectedRow);
        Snapshot.SelectedQuest.QuestRowHandle.DataTable = Model->Table.Get();
        const TScriptInterface<IHorizonQuestContextInterface> Context = QueryContext(*Model);
        Snapshot.QuestState = Model->Manager->GetQuestState(Snapshot.SelectedQuest);
        Snapshot.Accept = UHorizonQuestLibrary::DiagnoseQuestAcceptance(
            Model->Manager.Get(), Snapshot.SelectedQuest, Context);
        Snapshot.Complete = UHorizonQuestLibrary::DiagnoseQuestCompletion(
            Model->Manager.Get(), Snapshot.SelectedQuest, Context);
        Snapshot.RequirementDisplayText.Empty();
        CachedManager = Model->Manager.Get();
        CachedContext = Context.GetObject();
        AcceptMetadata = DiagnosticText(Snapshot.Accept);
        CompleteMetadata = DiagnosticText(Snapshot.Complete);
        ScenarioLabel = Session->GetScenarioLabel();
        ++RefreshCount;
        Render();
    }

    void Render()
    {
        const TCHAR* ContextName = Snapshot.ContextMode == ENeutralQuestDiagnosticContext::Neutral ? TEXT("Neutral") :
            Snapshot.ContextMode == ENeutralQuestDiagnosticContext::Wrong ? TEXT("Wrong") : TEXT("None");
        SummaryText->SetText(FText::FromString(FString::Printf(
            TEXT("quest=%s | state=%s | scenario=%s | query_context=%s | refresh=%u\n")
            TEXT("Accept: passed=%d reason=%s | Complete: passed=%d reason=%s"),
            *Bounded(Snapshot.SelectedQuest.QuestRowHandle.RowName.ToString()), *EnumName(Snapshot.QuestState),
            *ScenarioLabel, ContextName, RefreshCount, Snapshot.Accept.Passed, *EnumName(Snapshot.Accept.Reason),
            Snapshot.Complete.Passed, *EnumName(Snapshot.Complete.Reason))));
        FString Text = Snapshot.SelectedPhase == EHorizonQuestEligibilityPhase::Accept ?
            AcceptMetadata : CompleteMetadata;
        if (!Snapshot.RequirementDisplayText.IsEmpty())
        {
            Text += TEXT("\nPresentation only (not the stable reason ID):\n") + Snapshot.RequirementDisplayText;
        }
        MetadataText->SetText(FText::FromString(Text));
    }

    void ShowDetails()
    {
        const FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::Find(World.Get());
        const FNeutralQuestHostModel* Model = Session ? Session->GetModel() : nullptr;
        // A reset replaces the session model: never pass an old table/context into a presentation hook.
        if (!Model || !CachedManager.IsValid() || CachedManager.Get() != Model->Manager.Get())
        {
            Snapshot.RequirementDisplayText = TEXT("Snapshot no longer matches the session. Explicitly Refresh first.");
            Render();
            return;
        }
        const FHorizonQuestEligibilityDiagnostic& Diagnostic =
            Snapshot.SelectedPhase == EHorizonQuestEligibilityPhase::Accept ? Snapshot.Accept : Snapshot.Complete;
        if (!Diagnostic.FailingRequirement)
        {
            Snapshot.RequirementDisplayText = TEXT("No failing Requirement in the selected cached phase.");
            Render();
            return;
        }
        TScriptInterface<IHorizonQuestContextInterface> Context;
        Context.SetObject(CachedContext.Get());
        Context.SetInterface(Cast<IHorizonQuestContextInterface>(CachedContext.Get()));
        UHorizonQuestRequirement* Requirement =
            Diagnostic.FailingRequirement->GetDefaultObject<UHorizonQuestRequirement>();
        const FText Presentation = Requirement->GetDisplayText(Model->Manager->GetOwner(),
            Diagnostic.FailingRequirementQuestInfo, Context, Diagnostic.RequirementData);
        Snapshot.RequirementDisplayText = Presentation.IsEmpty() ?
            TEXT("The failing Requirement returned no presentation text; its type and stable reason remain above.") :
            Bounded(Presentation.ToString(), 1024);
        Render();
    }

    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<AHorizonQuestCharacter> WrongContext;
    TWeakObjectPtr<UHorizonQuestManagerComponent> CachedManager;
    TWeakObjectPtr<UObject> CachedContext;
    TMap<FName, TSharedPtr<SWidget>> Controls;
    TSharedPtr<STextBlock> SummaryText;
    TSharedPtr<STextBlock> MetadataText;
    TSharedPtr<STextBlock> ActionText;
    FNeutralQuestDiagnosticSnapshot Snapshot;
    FName SelectedRow;
    FString AcceptMetadata;
    FString CompleteMetadata;
    FString ScenarioLabel;
    uint64 Generation = 0;
    uint32 RefreshCount = 0;
    bool bOpen = true;
};

struct FDiagnosticPanelEntry
{
    TSharedPtr<SWindow> Window;
    TSharedPtr<SNeutralQuestDiagnosticPanel> Content;
    TWeakPtr<SWidget> PreviousFocus;
};

TMap<TWeakObjectPtr<UWorld>, FDiagnosticPanelEntry>& Panels()
{
    static TMap<TWeakObjectPtr<UWorld>, FDiagnosticPanelEntry> Value;
    return Value;
}

void ClosePanel(TWeakObjectPtr<UWorld> World, bool bRequestDestroy = true, uint64 ExpectedGeneration = 0)
{
    const FDiagnosticPanelEntry* Existing = Panels().Find(World);
    if (ExpectedGeneration && (!Existing || !Existing->Content ||
        Existing->Content->GetGeneration() != ExpectedGeneration)) return;
    FDiagnosticPanelEntry Entry;
    if (!Panels().RemoveAndCopyValue(World, Entry)) return;
    if (Entry.Content) Entry.Content->Deactivate();
    if (!FSlateApplication::IsInitialized()) return;
    FSlateApplication& App = FSlateApplication::Get();
    if (bRequestDestroy && Entry.Window) App.RequestDestroyWindow(Entry.Window.ToSharedRef());
    const TSharedPtr<SWidget> PreviousFocus = Entry.PreviousFocus.Pin();
    FWidgetPath Path;
    if (PreviousFocus && App.GeneratePathToWidgetUnchecked(PreviousFocus.ToSharedRef(), Path))
    {
        App.SetKeyboardFocus(PreviousFocus, EFocusCause::SetDirectly);
    }
    else App.ClearKeyboardFocus(EFocusCause::Cleared);
}
}

bool FNeutralQuestDiagnosticPanel::Show(UWorld* World)
{
    if (!FSlateApplication::IsInitialized()) return false;
    if (Panels().Contains(TWeakObjectPtr<UWorld>(World))) return true;
    FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::FindOrCreate(World);
    if (!Session) return false;
    if (!Session->GetModel() && !Session->Perform(ENeutralQuestTeachingAction::ResetHandIn)) return false;
    FSlateApplication& App = FSlateApplication::Get();
    FDiagnosticPanelEntry Entry;
    Entry.PreviousFocus = App.GetKeyboardFocusedWidget();
    Entry.Content = SNew(SNeutralQuestDiagnosticPanel).World(World);
    Entry.Window = SNew(SWindow).Title(FText::FromString(TEXT("Horizon Quest: Explain Why")))
        .ClientSize(FVector2D(1000, 720)).SupportsMinimize(false).SupportsMaximize(false)
        [Entry.Content.ToSharedRef()];
    const TWeakObjectPtr<UWorld> WeakWorld(World);
    const uint64 Generation = Entry.Content->GetGeneration();
    Entry.Window->SetOnWindowClosed(FOnWindowClosed::CreateLambda(
        [WeakWorld, Generation](const TSharedRef<SWindow>&) { ClosePanel(WeakWorld, false, Generation); }));
    const TSharedRef<SWindow> Window = Entry.Window.ToSharedRef();
    Panels().Add(WeakWorld, MoveTemp(Entry));
    App.AddWindow(Window, true);
    if (!Window->GetNativeWindow())
    {
        ClosePanel(WeakWorld);
        return false;
    }
    return true;
}

void FNeutralQuestDiagnosticPanel::CloseWorld(UWorld* World)
{
    ClosePanel(TWeakObjectPtr<UWorld>(World));
}

void FNeutralQuestDiagnosticPanel::Shutdown()
{
    TArray<TWeakObjectPtr<UWorld>> Worlds;
    Panels().GetKeys(Worlds);
    for (TWeakObjectPtr<UWorld> World : Worlds) ClosePanel(World);
}

void FNeutralQuestDiagnosticPanel::RunConsole(const TArray<FString>& Args, UWorld* World)
{
    if (Args.Num() == 1 && Args[0].Equals(TEXT("show"), ESearchCase::IgnoreCase))
    {
        if (!Show(World))
        {
            UE_LOG(LogNeutralQuestDiagnosticPanel, Warning, TEXT("Load the Demo map in game/PIE with Slate first."));
        }
        return;
    }
    if (Args.Num() == 1 && Args[0].Equals(TEXT("close"), ESearchCase::IgnoreCase))
    {
        CloseWorld(World);
        return;
    }
    UE_LOG(LogNeutralQuestDiagnosticPanel, Warning, TEXT("Use HorizonQuestDemo.ExplainWhy <show|close>."));
}

#if WITH_DEV_AUTOMATION_TESTS
bool FNeutralQuestDiagnosticPanel::HasPanel(TWeakObjectPtr<UWorld> World)
{
    return Panels().Contains(World);
}

TSharedPtr<SWindow> FNeutralQuestDiagnosticPanel::GetWindow(UWorld* World)
{
    const FDiagnosticPanelEntry* Entry = Panels().Find(TWeakObjectPtr<UWorld>(World));
    return Entry ? Entry->Window : nullptr;
}

TSharedPtr<SWidget> FNeutralQuestDiagnosticPanel::GetControl(UWorld* World, FName Name)
{
    const FDiagnosticPanelEntry* Entry = Panels().Find(TWeakObjectPtr<UWorld>(World));
    return Entry && Entry->Content ? Entry->Content->GetControl(Name) : nullptr;
}

bool FNeutralQuestDiagnosticPanel::GetSnapshot(UWorld* World, FNeutralQuestDiagnosticSnapshot& OutSnapshot)
{
    const FDiagnosticPanelEntry* Entry = Panels().Find(TWeakObjectPtr<UWorld>(World));
    if (!Entry || !Entry->Content) return false;
    OutSnapshot = Entry->Content->GetSnapshot();
    return true;
}

uint64 FNeutralQuestDiagnosticPanel::GetGeneration(UWorld* World)
{
    const FDiagnosticPanelEntry* Entry = Panels().Find(TWeakObjectPtr<UWorld>(World));
    return Entry && Entry->Content ? Entry->Content->GetGeneration() : 0;
}

uint32 FNeutralQuestDiagnosticPanel::GetRefreshCount(UWorld* World)
{
    const FDiagnosticPanelEntry* Entry = Panels().Find(TWeakObjectPtr<UWorld>(World));
    return Entry && Entry->Content ? Entry->Content->GetRefreshCount() : 0;
}

FString FNeutralQuestDiagnosticPanel::GetStatus(UWorld* World)
{
    const FDiagnosticPanelEntry* Entry = Panels().Find(TWeakObjectPtr<UWorld>(World));
    return Entry && Entry->Content ? Entry->Content->GetStatus() : FString();
}
#endif
