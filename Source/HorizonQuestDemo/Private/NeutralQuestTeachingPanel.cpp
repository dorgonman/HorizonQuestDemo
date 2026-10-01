#include "NeutralQuestTeachingPanel.h"

#include "NeutralQuestTeachingSession.h"
#include "NeutralQuestDiagnosticPanel.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Layout/WidgetPath.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogNeutralQuestTeachingPanel, Log, All);

namespace
{
class SNeutralQuestTeachingPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SNeutralQuestTeachingPanel) {}
        SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, World)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        World = Args._World;
        if (const FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::Find(World.Get()))
        {
            const FString Label = Session->GetScenarioLabel();
            if (Label == TEXT("B")) ResetAction = ENeutralQuestTeachingAction::ResetEarlyInteraction;
            if (Label == TEXT("C")) ResetAction = ENeutralQuestTeachingAction::ResetArchive;
        }
        ChildSlot
        [
            SNew(SBorder).Padding(16)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
                [SNew(STextBlock).Text(FText::FromString(TEXT("Horizon Quest: neutral teaching examples")))]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("ScenarioA"), TEXT("A: Explicit hand-in"),
                        ENeutralQuestTeachingAction::ResetHandIn)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("ScenarioB"), TEXT("B: Early interaction"),
                        ENeutralQuestTeachingAction::ResetEarlyInteraction)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("ScenarioC"), TEXT("C: Archive restore"),
                        ENeutralQuestTeachingAction::ResetArchive)]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
                [SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return Instructions(); })]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [Button(TEXT("Reset"), TEXT("Reset this example"), [this]() { Execute(ResetAction); })]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("Accept"), TEXT("Accept"), ENeutralQuestTeachingAction::Accept)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("Collect"), TEXT("Collect one"), ENeutralQuestTeachingAction::Collect)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("Lose"), TEXT("Lose one"), ENeutralQuestTeachingAction::LoseSample)]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("Interact"), TEXT("Interact"), ENeutralQuestTeachingAction::Interact)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("Ready"), TEXT("Provider ready"), ENeutralQuestTeachingAction::ProviderReady)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("Unavailable"), TEXT("Provider unavailable"),
                        ENeutralQuestTeachingAction::ProviderUnavailable)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("HandIn"), TEXT("Explicit hand-in"), ENeutralQuestTeachingAction::Submit)]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("Snapshot"), TEXT("Snapshot manager"), ENeutralQuestTeachingAction::Snapshot)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("Restore"), TEXT("Restore manager"), ENeutralQuestTeachingAction::Restore)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [ActionButton(TEXT("Stale"), TEXT("Try old callback"), ENeutralQuestTeachingAction::SubmitStale)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [Button(TEXT("Close"), TEXT("Close panel (Esc)"), [this]()
                    {
                        FNeutralQuestTeachingPanel::CloseWorld(World.Get());
                    })]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
                [SAssignNew(StatusText, STextBlock).AutoWrapText(true).Text_Lambda([this]()
                {
                    return FText::FromString(ProjectStatus());
                })]
                + SVerticalBox::Slot().AutoHeight()
                [Button(TEXT("ExplainWhy"), TEXT("Explain Why: open read-only diagnostics"), [this]()
                {
                    FNeutralQuestDiagnosticPanel::Show(World.Get());
                })]
                + SVerticalBox::Slot().AutoHeight()
                [SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(
                    TEXT("Controls use the same checked teaching entrypoint as the console. ")
                    TEXT("Tab / Shift+Tab navigate; Space or Enter activates. ")
                    TEXT("Reset clears this transient example. Closing only hides the panel.")))]
            ]
        ];
    }

    virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
    {
        if (bOpen && Event.GetKey() == EKeys::Escape)
        {
            FNeutralQuestTeachingPanel::CloseWorld(World.Get());
            return FReply::Handled();
        }
        return SCompoundWidget::OnKeyDown(Geometry, Event);
    }

    TSharedPtr<SWidget> GetControl(FName Name) const
    {
        const TSharedPtr<SWidget>* Found = Controls.Find(Name);
        return Found ? *Found : nullptr;
    }

    FString DisplayedStatus() const
    {
        return StatusText ? StatusText->GetText().ToString() : FString();
    }

    void Deactivate()
    {
        bOpen = false;
        for (const TPair<FName, TSharedPtr<SWidget>>& Control : Controls)
        {
            if (Control.Value) Control.Value->SetEnabled(false);
        }
    }

    FString ProjectStatus() const
    {
        const FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::Find(World.Get());
        const FNeutralQuestHostModel* Model = Session ? Session->GetModel() : nullptr;
        if (!Model) return TEXT("Teaching world/session unavailable.");
        return FString::Printf(
            TEXT("Scenario=%s | Step=NeutralStep | collected=%d | interaction=%d\n")
            TEXT("provider=%d | condition=%d | active=%d | eligible=%d | complete=%d\n")
            TEXT("last_action=%s | accepted=%d | rewards=%d | operation=%d | archive=%d"),
            *Session->GetScenarioLabel(), Session->GetCollectedCount(), Model->Context->HasRecordedInteraction(),
            Model->Context->IsProviderAvailable(), Model->Context->IsCurrentConditionSatisfied(),
            Model->Manager->IsQuestInProgress(Model->StepInfo),
            Model->Manager->IsQuestCompletable(Model->StepInfo, Model->Context->AsQuestContext()),
            Model->Manager->IsQuestSuccess(Model->StepInfo), *LastAction, Session->WasLastActionAccepted(),
            Model->Context->GetRewardCount(), Session->GetHandIn()->GetOperationToken().IsValid(),
            Session->HasArchive());
    }

private:
    TSharedRef<SWidget> Button(FName Name, const TCHAR* Label, TFunction<void()> Operation)
    {
        const TWeakPtr<SNeutralQuestTeachingPanel> WeakThis = SharedThis(this);
        TSharedRef<SButton> Control = SNew(SButton)
            .HAlign(HAlign_Center)
            .OnClicked_Lambda([WeakThis, Operation = MoveTemp(Operation)]()
            {
                // External references to closed controls must not keep or dereference the panel.
                const TSharedPtr<SNeutralQuestTeachingPanel> Panel = WeakThis.Pin();
                if (Panel && Panel->bOpen) Operation();
                return FReply::Handled();
            })
            [SNew(STextBlock).Text(FText::FromString(Label))];
        Controls.Add(Name, Control);
        return Control;
    }

    TSharedRef<SWidget> ActionButton(FName Name, const TCHAR* Label, ENeutralQuestTeachingAction Action)
    {
        return Button(Name, Label, [this, Action, Name]()
        {
            if (Action == ENeutralQuestTeachingAction::ResetHandIn ||
                Action == ENeutralQuestTeachingAction::ResetEarlyInteraction ||
                Action == ENeutralQuestTeachingAction::ResetArchive)
            {
                ResetAction = Action;
            }
            Execute(Action, Name.ToString());
        });
    }

    void Execute(ENeutralQuestTeachingAction Action, const FString& Label = TEXT("Reset"))
    {
        if (!bOpen) return;
        // Resolve the weak world and its current session for every callback; never keep a session pointer.
        FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::Find(World.Get());
        if (Session)
        {
            Session->Perform(Action);
            LastAction = Label;
        }
    }

    FText Instructions() const
    {
        const FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::Find(World.Get());
        const FString Label = Session ? Session->GetScenarioLabel() : FString();
        if (Label == TEXT("B"))
        {
            return FText::FromString(TEXT("Expected: interact before acceptance, then accept and hand in. ")
                TEXT("The recorded interaction persists; acceptance alone never grants a reward."));
        }
        if (Label == TEXT("C"))
        {
            return FText::FromString(TEXT("Expected: accept, snapshot, hand in, make the provider unavailable, ")
                TEXT("then restore twice. Archive restores quest state, not external rewards or provider facts. ")
                TEXT("The old callback must be rejected."));
        }
        return FText::FromString(TEXT("Expected: accept, collect three, then explicitly hand in. ")
            TEXT("Reaching three only makes the step eligible; early or duplicate hand-in grants no reward."));
    }

    TWeakObjectPtr<UWorld> World;
    bool bOpen = true;
    ENeutralQuestTeachingAction ResetAction = ENeutralQuestTeachingAction::ResetHandIn;
    FString LastAction = TEXT("None");
    TSharedPtr<STextBlock> StatusText;
    TMap<FName, TSharedPtr<SWidget>> Controls;
};

struct FPanelEntry
{
    TSharedPtr<SWindow> Window;
    TSharedPtr<SNeutralQuestTeachingPanel> Content;
    TWeakPtr<SWidget> PreviousFocus;
};

TMap<TWeakObjectPtr<UWorld>, FPanelEntry>& Panels()
{
    static TMap<TWeakObjectPtr<UWorld>, FPanelEntry> Value;
    return Value;
}

void ClosePanel(TWeakObjectPtr<UWorld> World, bool bRequestDestroy = true)
{
    FPanelEntry Entry;
    if (!Panels().RemoveAndCopyValue(World, Entry) || !FSlateApplication::IsInitialized()) return;
    FSlateApplication& App = FSlateApplication::Get();
    if (Entry.Content) Entry.Content->Deactivate();
    if (bRequestDestroy && Entry.Window) App.RequestDestroyWindow(Entry.Window.ToSharedRef());
    TSharedPtr<SWidget> PreviousFocus = Entry.PreviousFocus.Pin();
    FWidgetPath Path;
    if (PreviousFocus && App.GeneratePathToWidgetUnchecked(PreviousFocus.ToSharedRef(), Path))
    {
        App.SetKeyboardFocus(PreviousFocus, EFocusCause::SetDirectly);
    }
    else
    {
        App.ClearKeyboardFocus(EFocusCause::Cleared);
    }
}
}

bool FNeutralQuestTeachingPanel::Show(UWorld* World)
{
    if (!FSlateApplication::IsInitialized()) return false;
    if (Panels().Contains(TWeakObjectPtr<UWorld>(World))) return true;
    FNeutralQuestTeachingSession* Session = FNeutralQuestTeachingSession::FindOrCreate(World);
    if (!Session) return false;
    if (!Session->GetModel())
    {
        if (!Session->Perform(ENeutralQuestTeachingAction::ResetHandIn)) return false;
    }
    const FString Label = Session->GetScenarioLabel();
    if (Label != TEXT("A") && Label != TEXT("B") && Label != TEXT("C")) return false;

    FSlateApplication& App = FSlateApplication::Get();
    FPanelEntry Entry;
    Entry.PreviousFocus = App.GetKeyboardFocusedWidget();
    Entry.Content = SNew(SNeutralQuestTeachingPanel).World(World);
    Entry.Window = SNew(SWindow)
        .Title(FText::FromString(TEXT("Horizon Quest Teaching")))
        .ClientSize(FVector2D(800, 470))
        .SupportsMinimize(false).SupportsMaximize(false)
        [Entry.Content.ToSharedRef()];
    const TWeakObjectPtr<UWorld> WeakWorld(World);
    Entry.Window->SetOnWindowClosed(FOnWindowClosed::CreateLambda([WeakWorld](const TSharedRef<SWindow>&)
    {
        ClosePanel(WeakWorld, false);
    }));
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

void FNeutralQuestTeachingPanel::CloseWorld(UWorld* World)
{
    ClosePanel(TWeakObjectPtr<UWorld>(World));
}

void FNeutralQuestTeachingPanel::Shutdown()
{
    TArray<TWeakObjectPtr<UWorld>> Worlds;
    Panels().GetKeys(Worlds);
    for (TWeakObjectPtr<UWorld> World : Worlds) ClosePanel(World);
}

void FNeutralQuestTeachingPanel::RunConsole(const TArray<FString>& Args, UWorld* World)
{
    if (Args.Num() == 1 && Args[0].Equals(TEXT("show"), ESearchCase::IgnoreCase))
    {
        if (!Show(World))
        {
            UE_LOG(LogNeutralQuestTeachingPanel, Warning,
                TEXT("Load the Demo map in game/PIE with Slate; the panel supports examples A/B/C only."));
        }
        return;
    }
    if (Args.Num() == 1 && Args[0].Equals(TEXT("close"), ESearchCase::IgnoreCase))
    {
        CloseWorld(World);
        return;
    }
    UE_LOG(LogNeutralQuestTeachingPanel, Warning, TEXT("Use HorizonQuestDemo.TeachingPanel <show|close>."));
}

#if WITH_DEV_AUTOMATION_TESTS
bool FNeutralQuestTeachingPanel::HasPanel(TWeakObjectPtr<UWorld> World)
{
    return Panels().Contains(World);
}

TSharedPtr<SWindow> FNeutralQuestTeachingPanel::GetWindow(UWorld* World)
{
    const FPanelEntry* Entry = Panels().Find(TWeakObjectPtr<UWorld>(World));
    return Entry ? Entry->Window : nullptr;
}

TSharedPtr<SWidget> FNeutralQuestTeachingPanel::GetControl(UWorld* World, FName Name)
{
    const FPanelEntry* Entry = Panels().Find(TWeakObjectPtr<UWorld>(World));
    return Entry && Entry->Content ? Entry->Content->GetControl(Name) : nullptr;
}

FString FNeutralQuestTeachingPanel::GetStatus(UWorld* World)
{
    const FPanelEntry* Entry = Panels().Find(TWeakObjectPtr<UWorld>(World));
    return Entry && Entry->Content ? Entry->Content->DisplayedStatus() : FString();
}
#endif
