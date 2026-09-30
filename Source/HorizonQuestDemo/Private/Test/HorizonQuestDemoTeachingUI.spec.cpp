#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "NeutralQuestTeachingPanel.h"

#include "NeutralQuestTeachingSession.h"
#include "HorizonQuestMapOpenFixture.h"
#include "HorizonQuestTeachingPIEFixture.h"
#include "Containers/Ticker.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Layout/WidgetPath.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Tests/AutomationEditorCommon.h"
#include "Widgets/SWindow.h"

BEGIN_DEFINE_SPEC(FHorizonQuestDemoTeachingUISpec, "Game.HorizonQuestDemo.TeachingUI",
    EAutomationTestFlags::ProductFilter | EAutomationTestFlags::EditorContext | EAutomationTestFlags::NonNullRHI)
    FHorizonQuestMapOpenFixture MapOpenFixture;
    TWeakObjectPtr<UWorld> TestWorld;
    TWeakObjectPtr<UWorld> OldWorld;
    TStrongObjectPtr<UHorizonQuestDemoHandIn> OldHandIn;
    TStrongObjectPtr<UHorizonQuestDemoNeutralContext> OldContext;
    TSharedPtr<SWidget> OldControl;
    FVector2D OldPointerPosition;
    UWorld* SecondaryWorld = nullptr;
    FGuid SecondaryToken;
    FGuid OldToken;
    TWeakObjectPtr<UHorizonQuestManagerComponent> EffectManager;
    FDelegateHandle AcceptEffectHandle;
    FDelegateHandle CompleteEffectHandle;
    int32 RestoreAcceptEffects = 0;
    int32 RestoreCompleteEffects = 0;
    FTSTicker::FDelegateHandle InputTicker;
    TArray<TFunction<void()>> Steps;
    FDoneDelegate StepsDone;
    int32 StepIndex = 0;
    double Deadline = 0;
    bool bOwnsPIE = false;
    bool IsPanelReady() const;
    bool Click(FName Name);
    bool Press(FKey Key, bool bShift = false);
    void RunSteps(TArray<TFunction<void()>> InSteps, const FDoneDelegate& Done);
    FNeutralQuestTeachingSession* Session() const;
    const FNeutralQuestHostModel* Model() const;
    void CheckStatus(const TCHAR* Expected);
    void Capture(const TCHAR* FileName);
END_DEFINE_SPEC(FHorizonQuestDemoTeachingUISpec)

FNeutralQuestTeachingSession* FHorizonQuestDemoTeachingUISpec::Session() const
{
    return FNeutralQuestTeachingSession::Find(TestWorld.Get());
}

const FNeutralQuestHostModel* FHorizonQuestDemoTeachingUISpec::Model() const
{
    const FNeutralQuestTeachingSession* Current = Session();
    return Current ? Current->GetModel() : nullptr;
}

bool FHorizonQuestDemoTeachingUISpec::IsPanelReady() const
{
    const TSharedPtr<SWindow> Window = FNeutralQuestTeachingPanel::GetWindow(TestWorld.Get());
    const TSharedPtr<SWidget> Control = FNeutralQuestTeachingPanel::GetControl(TestWorld.Get(), TEXT("Reset"));
    return Window && Window->GetNativeWindow() && Window->IsVisible() && !Window->IsWindowMinimized() &&
        Control && Control->GetCachedGeometry().GetLocalSize().X > 0 &&
        Control->GetCachedGeometry().GetLocalSize().Y > 0;
}

bool FHorizonQuestDemoTeachingUISpec::Click(FName Name)
{
    const TSharedPtr<SWindow> Window = FNeutralQuestTeachingPanel::GetWindow(TestWorld.Get());
    const TSharedPtr<SWidget> Control = FNeutralQuestTeachingPanel::GetControl(TestWorld.Get(), Name);
    if (!TestTrue(TEXT("A visible native panel is available for pointer input"), IsPanelReady()) ||
        !TestTrue(*FString::Printf(TEXT("Named UI control exists: %s"), *Name.ToString()), Control.IsValid()))
    {
        return false;
    }
    FSlateApplication& App = FSlateApplication::Get();
    FWidgetPath Path;
    if (!TestTrue(TEXT("The control has a live visible Slate path"),
        App.GeneratePathToWidgetUnchecked(Control.ToSharedRef(), Path))) return false;
    const FGeometry& Geometry = Control->GetCachedGeometry();
    const FVector2D Position = Geometry.LocalToAbsolute(Geometry.GetLocalSize() * 0.5f);
    const TSet<FKey> Released;
    TSet<FKey> Pressed;
    Pressed.Add(EKeys::LeftMouseButton);
    const FPointerEvent Move(0u, FSlateApplication::CursorPointerIndex, Position, Position,
        Released, FKey(), 0.f, FModifierKeysState());
    const FPointerEvent Down(0u, FSlateApplication::CursorPointerIndex, Position, Position,
        Pressed, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
    const FPointerEvent Up(0u, FSlateApplication::CursorPointerIndex, Position, Position,
        Released, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
    // Engine hit-testing, capture and routing: not a handler invocation or OnClicked broadcast.
    App.ProcessMouseMoveEvent(Move, false);
    const bool bDownHandled = App.ProcessMouseButtonDownEvent(Window->GetNativeWindow(), Down);
    const bool bUpHandled = App.ProcessMouseButtonUpEvent(Up);
    TestTrue(*FString::Printf(TEXT("Slate routed pointer-down: %s"), *Name.ToString()), bDownHandled);
    TestTrue(*FString::Printf(TEXT("Slate routed pointer-up: %s"), *Name.ToString()), bUpHandled);
    return bDownHandled && bUpHandled;
}

bool FHorizonQuestDemoTeachingUISpec::Press(FKey Key, bool bShift)
{
    FSlateApplication& App = FSlateApplication::Get();
    const FModifierKeysState Modifiers(bShift, false, false, false, false, false, false, false, false);
    const FKeyEvent Event(Key, Modifiers, 0u, false, 0u, 0u);
    const bool bHandled = App.ProcessKeyDownEvent(Event);
    App.ProcessKeyUpEvent(Event);
    TestTrue(*FString::Printf(TEXT("Slate routed key-down: %s"), *Key.ToString()), bHandled);
    return bHandled;
}

void FHorizonQuestDemoTeachingUISpec::RunSteps(TArray<TFunction<void()>> InSteps, const FDoneDelegate& Done)
{
    if (!bOwnsPIE || !TestWorld.IsValid())
    {
        AddError(TEXT("UI input requires this test's own loaded PIE world."));
        Done.ExecuteIfBound();
        return;
    }
    Steps = MoveTemp(InSteps);
    StepsDone = Done;
    StepIndex = 0;
    Deadline = FPlatformTime::Seconds() + 20.0;
    InputTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float)
    {
        if (FPlatformTime::Seconds() > Deadline)
        {
            AddError(TEXT("Timed out waiting for visible native panel / routed-input steps."));
            const FDoneDelegate Completed = StepsDone;
            StepsDone.Unbind();
            Steps.Empty();
            InputTicker.Reset();
            Completed.ExecuteIfBound();
            return false;
        }
        if (StepIndex == 0 && !IsPanelReady()) return true;
        if (StepIndex >= Steps.Num())
        {
            const FDoneDelegate Completed = StepsDone;
            StepsDone.Unbind();
            Steps.Empty();
            InputTicker.Reset();
            Completed.ExecuteIfBound();
            return false;
        }
        Steps[StepIndex++]();
        return true;
    }), 0.15f);
}

void FHorizonQuestDemoTeachingUISpec::CheckStatus(const TCHAR* Expected)
{
    TestTrue(*FString::Printf(TEXT("Visible status contains independent expected value: %s"), Expected),
        FNeutralQuestTeachingPanel::GetStatus(TestWorld.Get()).Contains(Expected));
}

void FHorizonQuestDemoTeachingUISpec::Capture(const TCHAR* FileName)
{
    const TSharedPtr<SWindow> Window = FNeutralQuestTeachingPanel::GetWindow(TestWorld.Get());
    if (!TestTrue(TEXT("Capture uses a visible non-minimized native panel"), IsPanelReady())) return;
    FWidgetPath Path;
    FSlateApplication& App = FSlateApplication::Get();
    if (!TestTrue(TEXT("Capture has a live Slate path"),
        App.GeneratePathToWidgetUnchecked(Window.ToSharedRef(), Path))) return;
    TArray<FColor> Pixels;
    FIntVector Size;
    if (!TestTrue(TEXT("Slate renderer captured actual panel pixels"),
        App.TakeScreenshot(Window.ToSharedRef(), Pixels, Size))) return;
    if (!TestTrue(TEXT("Captured image dimensions and pixel count are valid"),
        Size.X > 0 && Size.Y > 0 && Pixels.Num() == Size.X * Size.Y)) return;
    bool bNonUniform = false;
    for (const FColor& Pixel : Pixels)
    {
        if (Pixel != Pixels[0]) { bNonUniform = true; break; }
    }
    if (!TestTrue(TEXT("Capture contains rendered content, not a uniform placeholder"), bNonUniform)) return;
    FString Directory;
    if (!FParse::Value(FCommandLine::Get(), TEXT("TeachingUICaptureDir="), Directory))
    {
        Directory = FPaths::Combine(FPaths::ProjectIntermediateDir(), TEXT("ValidationEvidence/teaching_ui/captures"));
    }
    Directory = FPaths::ConvertRelativePathToFull(Directory);
    if (!TestTrue(TEXT("Task-owned capture directory is available"),
        IFileManager::Get().MakeDirectory(*Directory, true))) return;
    TArray64<uint8> Png;
    FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Pixels), Png);
    TestTrue(*FString::Printf(TEXT("Actual rendered screenshot saved: %s"), FileName),
        !Png.IsEmpty() && FFileHelper::SaveArrayToFile(Png, *FPaths::Combine(Directory, FileName)));
}

void FHorizonQuestDemoTeachingUISpec::Define()
{
    LatentBeforeEach(FTimespan::FromSeconds(60), [this](const FDoneDelegate& Done)
    {
        bOwnsPIE = false;
        if (!TestNotNull(TEXT("Editor is available"), GEditor) ||
            !TestNull(TEXT("The UI test does not take over a foreign PIE session"), GEditor->PlayWorld))
        {
            Done.ExecuteIfBound();
            return;
        }
        FAutomationEditorCommonUtils::LoadMap(HorizonQuestTeachingPIE::Map);
        HorizonQuestTeachingPIE::StartOwnedPIE();
        bOwnsPIE = true;
        MapOpenFixture.Open(HorizonQuestTeachingPIE::Map, FDoneDelegate::CreateLambda([this, Done]()
        {
            TestWorld = HorizonQuestTeachingPIE::TeachingWorld();
            TestTrue(TEXT("Opt-in panel opens in the Engine-loaded Demo PIE world"),
                FNeutralQuestTeachingPanel::Show(TestWorld.Get()));
            Done.ExecuteIfBound();
        }), *this);
    });
    AfterEach([this]()
    {
        if (InputTicker.IsValid()) FTSTicker::RemoveTicker(InputTicker);
        InputTicker.Reset();
        StepsDone.Unbind();
        Steps.Empty();
        if (EffectManager.IsValid())
        {
            EffectManager->OnAcceptQuestEventNative.Remove(AcceptEffectHandle);
            EffectManager->OnCompleteQuestEventNative.Remove(CompleteEffectHandle);
        }
        AcceptEffectHandle.Reset();
        CompleteEffectHandle.Reset();
        EffectManager.Reset();
        FNeutralQuestTeachingPanel::CloseWorld(TestWorld.Get());
        OldHandIn.Reset();
        OldContext.Reset();
        OldControl.Reset();
        if (SecondaryWorld)
        {
            FNeutralQuestTeachingSession::Release(SecondaryWorld);
            HorizonQuestTeachingPIE::DestroySecondaryTeachingWorld(SecondaryWorld);
            SecondaryWorld = nullptr;
        }
        MapOpenFixture.Cleanup();
        if (bOwnsPIE && GEditor && GEditor->PlayWorld) GEditor->EndPlayMap();
        bOwnsPIE = false;
        TestWorld.Reset();
        OldWorld.Reset();
    });

    LatentIt("OriginalScenariosViaRoutedPointerInput", FTimespan::FromSeconds(60), [this](const FDoneDelegate& Done)
    {
        TArray<TFunction<void()>> Actions;
        Actions.Add([this]() { Click(TEXT("ScenarioA")); CheckStatus(TEXT("Scenario=A")); });
        Actions.Add([this]() { Click(TEXT("Accept")); });
        Actions.Add([this]()
        {
            Click(TEXT("HandIn"));
            if (!TestNotNull(TEXT("A model"), Model())) return;
            TestFalse(TEXT("Early UI hand-in is rejected"), Session()->WasLastActionAccepted());
            TestEqual(TEXT("Early UI hand-in grants no reward"), Model()->Context->GetRewardCount(), 0);
        });
        for (int32 Index = 0; Index < 3; ++Index) Actions.Add([this]() { Click(TEXT("Collect")); });
        Actions.Add([this]()
        {
            if (!TestNotNull(TEXT("Collected A model"), Model())) return;
            TestEqual(TEXT("Three actual UI collection inputs recorded three samples"),
                Session()->GetCollectedCount(), 3);
            TestTrue(TEXT("Three samples make the step eligible"),
                Model()->Manager->IsQuestCompletable(Model()->StepInfo, Model()->Context->AsQuestContext()));
            TestTrue(TEXT("Eligibility does not complete the step"),
                Model()->Manager->IsQuestInProgress(Model()->StepInfo));
            TestEqual(TEXT("Collection does not reward"), Model()->Context->GetRewardCount(), 0);
            CheckStatus(TEXT("collected=3")); CheckStatus(TEXT("eligible=1")); CheckStatus(TEXT("complete=0"));
        });
        Actions.Add([this]() { Click(TEXT("HandIn")); });
        Actions.Add([this]()
        {
            Click(TEXT("HandIn"));
            if (!TestNotNull(TEXT("Completed A model"), Model())) return;
            TestTrue(TEXT("Explicit UI hand-in completed the step"),
                Model()->Manager->IsQuestSuccess(Model()->StepInfo));
            TestEqual(TEXT("Duplicate UI hand-in never duplicates reward"), Model()->Context->GetRewardCount(), 1);
            CheckStatus(TEXT("accepted=0")); CheckStatus(TEXT("rewards=1"));
        });
        Actions.Add([this]()
        {
            Click(TEXT("Reset")); CheckStatus(TEXT("collected=0")); CheckStatus(TEXT("rewards=0"));
        });
        Actions.Add([this]() { Click(TEXT("ScenarioB")); });
        Actions.Add([this]() { Click(TEXT("Interact")); });
        Actions.Add([this]()
        {
            if (!TestNotNull(TEXT("B model"), Model())) return;
            TestTrue(TEXT("Actual interaction is recorded before acceptance"),
                Model()->Context->HasRecordedInteraction());
            TestFalse(TEXT("Interaction alone did not accept the step"),
                Model()->Manager->IsQuestInProgress(Model()->StepInfo));
            CheckStatus(TEXT("Scenario=B")); CheckStatus(TEXT("interaction=1"));
        });
        Actions.Add([this]() { Click(TEXT("Accept")); });
        Actions.Add([this]()
        {
            Click(TEXT("HandIn"));
            if (!TestNotNull(TEXT("Completed B model"), Model())) return;
            TestTrue(TEXT("Recorded interaction survives activation"), Model()->Context->HasRecordedInteraction());
            TestTrue(TEXT("B UI hand-in completes"), Model()->Manager->IsQuestSuccess(Model()->StepInfo));
            TestEqual(TEXT("B UI grants one independent reward"), Model()->Context->GetRewardCount(), 1);
        });
        Actions.Add([this]() { Click(TEXT("ScenarioC")); });
        Actions.Add([this]() { Click(TEXT("Accept")); });
        Actions.Add([this]() { Click(TEXT("Snapshot")); CheckStatus(TEXT("archive=1")); });
        Actions.Add([this]() { Click(TEXT("HandIn")); });
        Actions.Add([this]()
        {
            Click(TEXT("Unavailable"));
            if (!TestNotNull(TEXT("C external effect observation"), Model())) return;
            RestoreAcceptEffects = 0;
            RestoreCompleteEffects = 0;
            EffectManager = Model()->Manager.Get();
            AcceptEffectHandle = EffectManager->OnAcceptQuestEventNative.AddLambda(
                [this](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>)
                { ++RestoreAcceptEffects; });
            CompleteEffectHandle = EffectManager->OnCompleteQuestEventNative.AddLambda(
                [this](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>, bool)
                { ++RestoreCompleteEffects; });
        });
        Actions.Add([this]() { Click(TEXT("Restore")); });
        Actions.Add([this]() { Click(TEXT("Restore")); });
        Actions.Add([this]()
        {
            Click(TEXT("Stale"));
            if (!TestNotNull(TEXT("Restored C model"), Model())) return;
            TestTrue(TEXT("UI restore returns the step to active"),
                Model()->Manager->IsQuestInProgress(Model()->StepInfo));
            TestFalse(TEXT("Restored UI provider remains unavailable outside Archive"),
                Model()->Context->IsProviderAvailable());
            TestFalse(TEXT("Actual stale-callback UI input is rejected"), Session()->WasLastActionAccepted());
            TestEqual(TEXT("UI restores do not roll back or replay independent reward"),
                Model()->Context->GetRewardCount(), 1);
            TestEqual(TEXT("Actual UI restores emit no accept gameplay effects"), RestoreAcceptEffects, 0);
            TestEqual(TEXT("Actual UI restores emit no complete gameplay effects"), RestoreCompleteEffects, 0);
            CheckStatus(TEXT("Scenario=C")); CheckStatus(TEXT("provider=0"));
            CheckStatus(TEXT("complete=0")); CheckStatus(TEXT("rewards=1"));
        });
        RunSteps(MoveTemp(Actions), Done);
    });

    LatentIt("KeyboardFocusAndClose", FTimespan::FromSeconds(60), [this](const FDoneDelegate& Done)
    {
        TArray<TFunction<void()>> Actions;
        Actions.Add([this]()
        {
            const TSharedPtr<SWindow> Window = FNeutralQuestTeachingPanel::GetWindow(TestWorld.Get());
            TestTrue(TEXT("Repeated show is idempotent"), FNeutralQuestTeachingPanel::Show(TestWorld.Get()));
            TestTrue(TEXT("Repeated show preserves the single window"),
                Window == FNeutralQuestTeachingPanel::GetWindow(TestWorld.Get()));
            Click(TEXT("Reset"));
        });
        Actions.Add([this]()
        {
            Press(EKeys::Tab);
            TestTrue(TEXT("Tab navigates from Reset to Accept"), FSlateApplication::Get().GetKeyboardFocusedWidget() ==
                FNeutralQuestTeachingPanel::GetControl(TestWorld.Get(), TEXT("Accept")));
        });
        Actions.Add([this]()
        {
            Press(EKeys::SpaceBar);
            if (!TestNotNull(TEXT("Keyboard activation model"), Model())) return;
            TestTrue(TEXT("Space activates the actually focused Accept control"),
                Model()->Manager->IsQuestInProgress(Model()->StepInfo));
        });
        Actions.Add([this]()
        {
            Press(EKeys::Tab, true);
            TestTrue(TEXT("Shift+Tab returns to Reset"), FSlateApplication::Get().GetKeyboardFocusedWidget() ==
                FNeutralQuestTeachingPanel::GetControl(TestWorld.Get(), TEXT("Reset")));
        });
        Actions.Add([this]()
        {
            Press(EKeys::Enter);
            if (!TestNotNull(TEXT("Keyboard reset model"), Model())) return;
            TestFalse(TEXT("Enter on Reset clears the active attempt"),
                Model()->Manager->IsQuestInProgress(Model()->StepInfo));
            TestEqual(TEXT("Keyboard reset leaves a fresh reward observation"), Model()->Context->GetRewardCount(), 0);
        });
        Actions.Add([this]()
        {
            Press(EKeys::Escape);
            TestFalse(TEXT("Routed Escape closes and removes panel controls"),
                FNeutralQuestTeachingPanel::HasPanel(TestWorld));
            TestTrue(TEXT("Panel close does not destroy the semantic session"),
                FNeutralQuestTeachingSession::HasSession(TestWorld));
            TestTrue(TEXT("Panel can be shown again"), FNeutralQuestTeachingPanel::Show(TestWorld.Get()));
        });
        Actions.Add([this]() { Click(TEXT("Collect")); });
        Actions.Add([this]()
        {
            Click(TEXT("Close"));
            TestFalse(TEXT("Actual Close input removes the panel"), FNeutralQuestTeachingPanel::HasPanel(TestWorld));
            if (TestNotNull(TEXT("Close preserves session"), Session()))
                TestEqual(TEXT("Close does not reset collected facts"), Session()->GetCollectedCount(), 1);
            TestTrue(TEXT("Repeated reopen works"), FNeutralQuestTeachingPanel::Show(TestWorld.Get()));
        });
        Actions.Add([this]()
        {
            const TSharedPtr<SWindow> Window = FNeutralQuestTeachingPanel::GetWindow(TestWorld.Get());
            if (!TestTrue(TEXT("Native-close window exists"), Window && Window->GetNativeWindow())) return;
            FSlateApplication::Get().OnWindowClose(Window->GetNativeWindow().ToSharedRef());
            TestFalse(TEXT("Engine native-window close removes the panel entry"),
                FNeutralQuestTeachingPanel::HasPanel(TestWorld));
            FNeutralQuestTeachingPanel::CloseWorld(TestWorld.Get());
            FNeutralQuestTeachingPanel::CloseWorld(TestWorld.Get());
            TestFalse(TEXT("Repeated close is harmless"), FNeutralQuestTeachingPanel::HasPanel(TestWorld));
            TestFalse(TEXT("Null world cannot open a panel"), FNeutralQuestTeachingPanel::Show(nullptr));
            TestFalse(TEXT("Editor world is not a teaching gameplay world"),
                FNeutralQuestTeachingPanel::Show(GEditor->GetEditorWorldContext().World()));
            if (TestNotNull(TEXT("Supported session for unsupported-scenario control"), Session()))
            {
                Session()->Perform(ENeutralQuestTeachingAction::ResetFiniteRepeat);
                const FNeutralQuestHostModel* Before = Model();
                TestFalse(TEXT("The original-three panel does not overwrite scenario E"),
                    FNeutralQuestTeachingPanel::Show(TestWorld.Get()));
                TestTrue(TEXT("Rejected Show preserves advanced session model"), Before == Model());
                TestEqual(TEXT("Rejected Show preserves advanced identity"),
                    Session()->GetScenarioLabel(), FString(TEXT("E")));
            }
        });
        RunSteps(MoveTemp(Actions), Done);
    });

    LatentIt("WorldUnloadAndFreshPanel", FTimespan::FromSeconds(120), [this](const FDoneDelegate& Done)
    {
        TArray<TFunction<void()>> Actions;
        Actions.Add([this]() { Click(TEXT("Accept")); });
        for (int32 Index = 0; Index < 3; ++Index) Actions.Add([this]() { Click(TEXT("Collect")); });
        Actions.Add([this]()
        {
            if (!TestNotNull(TEXT("Old world UI session"), Session()) ||
                !TestNotNull(TEXT("Old model"), Model())) return;
            OldWorld = TestWorld;
            OldHandIn.Reset(Session()->GetHandIn());
            OldContext.Reset(Model()->Context.Get());
            OldToken = OldHandIn->GetOperationToken();
            OldControl = FNeutralQuestTeachingPanel::GetControl(TestWorld.Get(), TEXT("HandIn"));
            if (TestTrue(TEXT("Retain an old panel control for lifecycle observation"), OldControl.IsValid()))
            {
                const FGeometry& Geometry = OldControl->GetCachedGeometry();
                OldPointerPosition = Geometry.LocalToAbsolute(Geometry.GetLocalSize() * 0.5f);
            }
            TestTrue(TEXT("Old UI operation is eligible before actual unload"),
                Model()->Manager->IsQuestCompletable(Model()->StepInfo, Model()->Context->AsQuestContext()));
            // Lower-level concurrent initialized Game-world control, not another asset-loaded PIE/network peer.
            SecondaryWorld = HorizonQuestTeachingPIE::CreateSecondaryTeachingWorld();
            FNeutralQuestTeachingSession* Other = FNeutralQuestTeachingSession::FindOrCreate(SecondaryWorld);
            if (!TestNotNull(TEXT("Independent world B session"), Other)) return;
            TestTrue(TEXT("B uses the same formal early-interaction setup"),
                Other->Perform(ENeutralQuestTeachingAction::ResetEarlyInteraction));
            TestTrue(TEXT("B records its own interaction"), Other->Perform(ENeutralQuestTeachingAction::Interact));
            TestTrue(TEXT("B accepts its own checked operation"), Other->Perform(ENeutralQuestTeachingAction::Accept));
            SecondaryToken = Other->GetHandIn()->GetOperationToken();
            TestTrue(TEXT("B owns a distinct native panel"), FNeutralQuestTeachingPanel::Show(SecondaryWorld));
            const TSharedPtr<SWindow> WindowA = FNeutralQuestTeachingPanel::GetWindow(TestWorld.Get());
            const TSharedPtr<SWindow> WindowB = FNeutralQuestTeachingPanel::GetWindow(SecondaryWorld);
            if (WindowA && WindowB)
            {
                WindowB->MoveWindowTo(WindowA->GetPositionInScreen() +
                    FVector2D(WindowA->GetSizeInScreen().X + 64.f, 0));
            }
        });
        RunSteps(MoveTemp(Actions), FDoneDelegate::CreateLambda([this, Done]()
        {
            if (!bOwnsPIE || !GEditor || !GEditor->PlayWorld)
            {
                AddError(TEXT("Only this test's owned PIE session may be unloaded."));
                Done.ExecuteIfBound();
                return;
            }
            GEditor->EndPlayMap();
            TestFalse(TEXT("Engine-owned PIE unload closes its native panel"),
                FNeutralQuestTeachingPanel::HasPanel(OldWorld));
            TestFalse(TEXT("Engine-owned unload releases its teaching session"),
                FNeutralQuestTeachingSession::HasSession(OldWorld));
            if (TestNotNull(TEXT("Independent old callback observation"), OldHandIn.Get()))
            {
                TestFalse(TEXT("Unloaded UI callback is invalidated"), OldHandIn->GetOperationToken().IsValid());
                TestFalse(TEXT("Delayed old UI callback cannot complete"), OldHandIn->Submit(OldToken));
                TestEqual(TEXT("Unload did not reward an eligible old operation"), OldContext->GetRewardCount(), 0);
            }
            if (OldControl)
            {
                TestFalse(TEXT("Retained old panel control is disabled after unload"), OldControl->IsEnabled());
                FWidgetPath OldPath;
                TestFalse(TEXT("Closed old control has no live input path"),
                    FSlateApplication::Get().GeneratePathToWidgetUnchecked(OldControl.ToSharedRef(), OldPath));
                const TSet<FKey> Released;
                TSet<FKey> Pressed;
                Pressed.Add(EKeys::LeftMouseButton);
                FSlateApplication& App = FSlateApplication::Get();
                App.ProcessMouseMoveEvent(FPointerEvent(0u, FSlateApplication::CursorPointerIndex,
                    OldPointerPosition, OldPointerPosition, Released, FKey(), 0.f, FModifierKeysState()), false);
                App.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0u, FSlateApplication::CursorPointerIndex,
                    OldPointerPosition, OldPointerPosition, Pressed, EKeys::LeftMouseButton,
                    0.f, FModifierKeysState()));
                App.ProcessMouseButtonUpEvent(FPointerEvent(0u, FSlateApplication::CursorPointerIndex,
                    OldPointerPosition, OldPointerPosition, Released, EKeys::LeftMouseButton,
                    0.f, FModifierKeysState()));
            }
            FNeutralQuestTeachingSession* Other = FNeutralQuestTeachingSession::Find(SecondaryWorld);
            if (TestNotNull(TEXT("A unload preserves B session"), Other))
            {
                TestTrue(TEXT("A unload preserves B native panel"),
                    FNeutralQuestTeachingPanel::HasPanel(TWeakObjectPtr<UWorld>(SecondaryWorld)));
                TestEqual(TEXT("A teardown/stale screen input does not replace B token"),
                    Other->GetHandIn()->GetOperationToken(), SecondaryToken);
                TestTrue(TEXT("B still has its independent active operation"),
                    Other->GetModel()->Manager->IsQuestInProgress(Other->GetModel()->StepInfo));
                TestEqual(TEXT("A teardown/stale input gives B no reward"),
                    Other->GetModel()->Context->GetRewardCount(), 0);
                TestTrue(TEXT("B can finish through its normal checked hand-in"),
                    Other->Perform(ENeutralQuestTeachingAction::Submit));
                TestEqual(TEXT("Only B's own operation rewards B"), Other->GetModel()->Context->GetRewardCount(), 1);
            }
            // Remove B before the existing map fixture finds the fresh primary teaching world.
            if (SecondaryWorld)
            {
                FNeutralQuestTeachingSession::Release(SecondaryWorld);
                HorizonQuestTeachingPIE::DestroySecondaryTeachingWorld(SecondaryWorld);
                SecondaryWorld = nullptr;
            }
            HorizonQuestTeachingPIE::StartOwnedPIE();
            MapOpenFixture.Open(HorizonQuestTeachingPIE::Map, FDoneDelegate::CreateLambda([this, Done]()
            {
                TestWorld = HorizonQuestTeachingPIE::TeachingWorld();
                TestTrue(TEXT("Engine recreated a distinct world"), TestWorld != OldWorld);
                TestTrue(TEXT("Fresh native panel opens"), FNeutralQuestTeachingPanel::Show(TestWorld.Get()));
                TArray<TFunction<void()>> FreshActions;
                FreshActions.Add([this]()
                {
                    if (!TestNotNull(TEXT("Fresh UI model"), Model())) return;
                    TestEqual(TEXT("Fresh UI starts at zero collection"), Session()->GetCollectedCount(), 0);
                    TestEqual(TEXT("Fresh UI starts with no old reward"), Model()->Context->GetRewardCount(), 0);
                    TestFalse(TEXT("Fresh UI has no old Archive"), Session()->HasArchive());
                    CheckStatus(TEXT("Scenario=A")); CheckStatus(TEXT("archive=0"));
                    Click(TEXT("Accept"));
                });
                for (int32 Index = 0; Index < 3; ++Index) FreshActions.Add([this]() { Click(TEXT("Collect")); });
                FreshActions.Add([this]()
                {
                    if (!TestNotNull(TEXT("Eligible fresh UI model"), Model()) || !OldHandIn.Get()) return;
                    TestFalse(TEXT("Old token cannot submit into eligible fresh session"),
                        Session()->GetHandIn()->Submit(OldToken));
                    TestFalse(TEXT("Old owner cannot notify the fresh panel"), OldHandIn->Submit(OldToken));
                    TestEqual(TEXT("Stale callbacks grant no fresh reward"), Model()->Context->GetRewardCount(), 0);
                    Click(TEXT("HandIn"));
                    TestEqual(TEXT("Fresh actual UI input grants exactly one reward"),
                        Model()->Context->GetRewardCount(), 1);
                });
                RunSteps(MoveTemp(FreshActions), Done);
            }), *this);
        }));
    });

    LatentIt("RenderCapture", FTimespan::FromSeconds(60), [this](const FDoneDelegate& Done)
    {
        TArray<TFunction<void()>> Actions;
        Actions.Add([this]() { Click(TEXT("ScenarioA")); });
        Actions.Add([this]() { Click(TEXT("Accept")); });
        for (int32 Index = 0; Index < 3; ++Index) Actions.Add([this]() { Click(TEXT("Collect")); });
        Actions.Add([this]() { CheckStatus(TEXT("eligible=1")); Capture(TEXT("explicit-hand-in.png")); });
        Actions.Add([this]() { Click(TEXT("ScenarioB")); });
        Actions.Add([this]() { Click(TEXT("Interact")); });
        Actions.Add([this]() { CheckStatus(TEXT("active=0")); Capture(TEXT("early-interaction.png")); });
        Actions.Add([this]() { Click(TEXT("ScenarioC")); });
        Actions.Add([this]() { Click(TEXT("Accept")); });
        Actions.Add([this]() { Click(TEXT("Snapshot")); });
        Actions.Add([this]() { Click(TEXT("HandIn")); });
        Actions.Add([this]() { Click(TEXT("Unavailable")); });
        Actions.Add([this]() { Click(TEXT("Restore")); });
        Actions.Add([this]()
        {
            CheckStatus(TEXT("Scenario=C")); CheckStatus(TEXT("rewards=1")); CheckStatus(TEXT("provider=0"));
            Capture(TEXT("archive-restore.png"));
        });
        RunSteps(MoveTemp(Actions), Done);
    });
}

#endif
