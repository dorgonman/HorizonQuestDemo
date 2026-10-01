#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "NeutralQuestDiagnosticPanel.h"

#include "NeutralQuestTeachingSession.h"
#include "Test/HorizonQuestDemoDiagnosticUITestTypes.h"
#include "HorizonQuestMapOpenFixture.h"
#include "HorizonQuestTeachingPIEFixture.h"
#include "HorizonQuestCharacter.h"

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

using namespace HorizonQuestDemoDiagnosticUITests;

BEGIN_DEFINE_SPEC(FHorizonQuestDemoDiagnosticUISpec, "Game.HorizonQuestDemo.DiagnosticUI",
    EAutomationTestFlags::ProductFilter | EAutomationTestFlags::EditorContext | EAutomationTestFlags::NonNullRHI)
    FHorizonQuestMapOpenFixture MapOpenFixture;
    TWeakObjectPtr<UWorld> TestWorld;
    TWeakObjectPtr<UWorld> OldWorld;
    TStrongObjectPtr<UHorizonQuestDemoHandIn> OldHandIn;
    TStrongObjectPtr<UHorizonQuestDemoNeutralContext> OldContext;
    TSharedPtr<SWidget> OldControl;
    FVector2D OldPosition;
    FGuid OldToken;
    UWorld* SecondaryWorld = nullptr;
    FGuid SecondaryToken;
    uint32 SecondaryRefreshCount = 0;
    TWeakObjectPtr<UHorizonQuestManagerComponent> EffectManager;
    FDelegateHandle AcceptHandle;
    FDelegateHandle CompleteHandle;
    FDelegateHandle RewardHandle;
    FDelegateHandle StateHandle;
    int32 AcceptEffects = 0;
    int32 CompleteEffects = 0;
    int32 RewardEffects = 0;
    int32 StateEffects = 0;
    FHorizonQuestArchiveData BeforeArchive;
    FHorizonQuestGraphNodeData BeforeStep;
    bool bHadStep = false;
    int32 BeforeRewardCount = 0;
    int32 BeforeAccept = 0;
    int32 BeforeComplete = 0;
    int32 BeforeReward = 0;
    int32 BeforeState = 0;
    FGuid BeforeToken;
    FRequirementObservation RequirementObservation;
    TUniquePtr<FScopedRequirementObservation> RequirementScope;
    uint32 CachedRefreshCount = 0;
    int32 CachedCheckCount = 0;
    int32 CachedDisplayCount = 0;
    FTSTicker::FDelegateHandle InputTicker;
    TArray<TFunction<void()>> Steps;
    FDoneDelegate StepsDone;
    int32 StepIndex = 0;
    double Deadline = 0;
    bool bOwnsPIE = false;
    bool IsPanelReady() const;
    bool Click(FName Name);
    bool Press(FKey Key);
    void RunSteps(TArray<TFunction<void()>> Actions, const FDoneDelegate& Done);
    FNeutralQuestTeachingSession* Session() const;
    const FNeutralQuestHostModel* Model() const;
    FNeutralQuestDiagnosticSnapshot Snapshot();
    void RemoveEffectObservers();
    void ObserveEffects();
    void MarkReadOnlyBaseline();
    void CheckReadOnly();
    void RememberCachedCounts();
    void CheckCachedCounts();
    void CheckStatus(const TCHAR* Text);
    void Capture(const TCHAR* FileName);
END_DEFINE_SPEC(FHorizonQuestDemoDiagnosticUISpec)

FNeutralQuestTeachingSession* FHorizonQuestDemoDiagnosticUISpec::Session() const
{
    return FNeutralQuestTeachingSession::Find(TestWorld.Get());
}

const FNeutralQuestHostModel* FHorizonQuestDemoDiagnosticUISpec::Model() const
{
    return Session() ? Session()->GetModel() : nullptr;
}

FNeutralQuestDiagnosticSnapshot FHorizonQuestDemoDiagnosticUISpec::Snapshot()
{
    FNeutralQuestDiagnosticSnapshot Result;
    TestTrue(TEXT("Read-only panel snapshot exists"),
        FNeutralQuestDiagnosticPanel::GetSnapshot(TestWorld.Get(), Result));
    return Result;
}

bool FHorizonQuestDemoDiagnosticUISpec::IsPanelReady() const
{
    const auto Window = FNeutralQuestDiagnosticPanel::GetWindow(TestWorld.Get());
    const auto Control = FNeutralQuestDiagnosticPanel::GetControl(TestWorld.Get(), TEXT("Refresh"));
    return Window && Window->GetNativeWindow() && Window->IsVisible() && !Window->IsWindowMinimized()
        && Control && Control->GetCachedGeometry().GetLocalSize().X > 0
        && Control->GetCachedGeometry().GetLocalSize().Y > 0;
}

bool FHorizonQuestDemoDiagnosticUISpec::Click(FName Name)
{
    const auto Window = FNeutralQuestDiagnosticPanel::GetWindow(TestWorld.Get());
    const auto Control = FNeutralQuestDiagnosticPanel::GetControl(TestWorld.Get(), Name);
    if (!TestTrue(TEXT("Routed input targets the visible native inspector"), IsPanelReady())
        || !TestTrue(*FString::Printf(TEXT("Named control exists: %s"), *Name.ToString()), Control.IsValid()))
    {
        return false;
    }
    FSlateApplication& App = FSlateApplication::Get();
    FWidgetPath Path;
    if (!TestTrue(TEXT("Control has a live visible Slate path"),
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
    // Same Engine hit-test/capture/routing path as the retained teaching UI tests, never handler invocation.
    App.ProcessMouseMoveEvent(Move, false);
    const bool DownHandled = App.ProcessMouseButtonDownEvent(Window->GetNativeWindow(), Down);
    const bool UpHandled = App.ProcessMouseButtonUpEvent(Up);
    TestTrue(*FString::Printf(TEXT("Slate routed pointer-down: %s"), *Name.ToString()), DownHandled);
    TestTrue(*FString::Printf(TEXT("Slate routed pointer-up: %s"), *Name.ToString()), UpHandled);
    return DownHandled && UpHandled;
}

bool FHorizonQuestDemoDiagnosticUISpec::Press(FKey Key)
{
    FSlateApplication& App = FSlateApplication::Get();
    const FKeyEvent Event(Key, FModifierKeysState(), 0u, false, 0u, 0u);
    const bool Handled = App.ProcessKeyDownEvent(Event);
    App.ProcessKeyUpEvent(Event);
    TestTrue(*FString::Printf(TEXT("Slate routed key-down: %s"), *Key.ToString()), Handled);
    return Handled;
}

void FHorizonQuestDemoDiagnosticUISpec::RunSteps(TArray<TFunction<void()>> Actions, const FDoneDelegate& Done)
{
    if (!bOwnsPIE || !TestWorld.IsValid())
    {
        AddError(TEXT("Diagnostic UI requires this test's Engine-loaded PIE world."));
        Done.ExecuteIfBound();
        return;
    }
    Steps = MoveTemp(Actions);
    StepsDone = Done;
    StepIndex = 0;
    Deadline = FPlatformTime::Seconds() + 30.0;
    InputTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float)
    {
        if (FPlatformTime::Seconds() > Deadline)
        {
            AddError(TEXT("Timed out waiting for the diagnostic panel and routed-input steps."));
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

void FHorizonQuestDemoDiagnosticUISpec::RemoveEffectObservers()
{
    if (EffectManager.IsValid())
    {
        EffectManager->OnAcceptQuestEventNative.Remove(AcceptHandle);
        EffectManager->OnCompleteQuestEventNative.Remove(CompleteHandle);
        EffectManager->OnReceiveQuestRewardEventNative.Remove(RewardHandle);
        EffectManager->OnQuestStateChangedEventNative.Remove(StateHandle);
    }
    AcceptHandle.Reset();
    CompleteHandle.Reset();
    RewardHandle.Reset();
    StateHandle.Reset();
    EffectManager.Reset();
}

void FHorizonQuestDemoDiagnosticUISpec::ObserveEffects()
{
    RemoveEffectObservers();
    if (!TestNotNull(TEXT("Independent effect observation has a semantic model"), Model())) return;
    AcceptEffects = CompleteEffects = RewardEffects = StateEffects = 0;
    EffectManager = Model()->Manager.Get();
    AcceptHandle = EffectManager->OnAcceptQuestEventNative.AddLambda(
        [this](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>) { ++AcceptEffects; });
    CompleteHandle = EffectManager->OnCompleteQuestEventNative.AddLambda(
        [this](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>, bool) { ++CompleteEffects; });
    RewardHandle = EffectManager->OnReceiveQuestRewardEventNative.AddLambda(
        [this](const FHorizonQuestInfo&, TScriptInterface<IHorizonQuestContextInterface>,
            const UHorizonQuestManagerComponent::THorizonQuestRewardData&) { ++RewardEffects; });
    StateHandle = EffectManager->OnQuestStateChangedEventNative.AddLambda(
        [this](const FHorizonQuestGraphNodeData&, EHorizonQuestState, EHorizonQuestState) { ++StateEffects; });
}

void FHorizonQuestDemoDiagnosticUISpec::MarkReadOnlyBaseline()
{
    if (!TestNotNull(TEXT("Read-only baseline has a model"), Model())) return;
    BeforeArchive.Data.Reset();
    Model()->Manager->GetArchiveData(BeforeArchive);
    const auto* Step = Model()->Manager->GetQuestData(Model()->StepInfo);
    bHadStep = Step != nullptr;
    BeforeStep = Step ? *Step : FHorizonQuestGraphNodeData{};
    BeforeRewardCount = Model()->Context->GetRewardCount();
    BeforeToken = Session()->GetHandIn()->GetOperationToken();
    BeforeAccept = AcceptEffects;
    BeforeComplete = CompleteEffects;
    BeforeReward = RewardEffects;
    BeforeState = StateEffects;
}

void FHorizonQuestDemoDiagnosticUISpec::CheckReadOnly()
{
    if (!TestNotNull(TEXT("Read-only assertion has the same model"), Model())) return;
    FHorizonQuestArchiveData After;
    Model()->Manager->GetArchiveData(After);
    TestTrue(TEXT("Inspector queries preserve manager Archive bytes"), After.Data == BeforeArchive.Data);
    TestEqual(TEXT("Independent host reward count is unchanged"),
        Model()->Context->GetRewardCount(), BeforeRewardCount);
    TestEqual(TEXT("Inspector cannot replace a checked hand-in token"),
        Session()->GetHandIn()->GetOperationToken(), BeforeToken);
    TestEqual(TEXT("No diagnostic Accept effects"), AcceptEffects, BeforeAccept);
    TestEqual(TEXT("No diagnostic Complete effects"), CompleteEffects, BeforeComplete);
    TestEqual(TEXT("No diagnostic reward dispatch"), RewardEffects, BeforeReward);
    TestEqual(TEXT("No diagnostic state change effects"), StateEffects, BeforeState);
    const auto* Step = Model()->Manager->GetQuestData(Model()->StepInfo);
    TestEqual(TEXT("Inspector preserves step record presence"), Step != nullptr, bHadStep);
    if (Step && bHadStep)
    {
        TestEqual(TEXT("Inspector preserves step state"), Step->QuestState, BeforeStep.QuestState);
        TestEqual(TEXT("Inspector preserves success history"), Step->SuccessCount, BeforeStep.SuccessCount);
        TestEqual(TEXT("Inspector preserves failure history"), Step->FailedCount, BeforeStep.FailedCount);
        TestEqual(TEXT("Inspector preserves accepted timestamp"), Step->AcceptedTime, BeforeStep.AcceptedTime);
        TestEqual(TEXT("Inspector preserves completed timestamp"), Step->CompletedTime, BeforeStep.CompletedTime);
    }
}

void FHorizonQuestDemoDiagnosticUISpec::RememberCachedCounts()
{
    CachedRefreshCount = FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get());
    CachedCheckCount = RequirementObservation.TotalChecks();
    CachedDisplayCount = RequirementObservation.TotalDisplays();
}

void FHorizonQuestDemoDiagnosticUISpec::CheckCachedCounts()
{
    TestEqual(TEXT("Cached read/paint/phase switch does not reevaluate diagnostics"),
        FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get()), CachedRefreshCount);
    TestEqual(TEXT("Cached projection does not replay Requirement checks"),
        RequirementObservation.TotalChecks(), CachedCheckCount);
    TestEqual(TEXT("Cached projection does not replay Requirement presentation"),
        RequirementObservation.TotalDisplays(), CachedDisplayCount);
}

void FHorizonQuestDemoDiagnosticUISpec::CheckStatus(const TCHAR* Text)
{
    TestTrue(*FString::Printf(TEXT("Visible bounded status contains: %s"), Text),
        FNeutralQuestDiagnosticPanel::GetStatus(TestWorld.Get()).Contains(Text));
}

void FHorizonQuestDemoDiagnosticUISpec::Capture(const TCHAR* FileName)
{
    if (!TestTrue(TEXT("Capture uses the visible non-minimized inspector"), IsPanelReady())) return;
    const auto Window = FNeutralQuestDiagnosticPanel::GetWindow(TestWorld.Get());
    FWidgetPath Path;
    FSlateApplication& App = FSlateApplication::Get();
    if (!TestTrue(TEXT("Capture uses a live Slate window path"),
        App.GeneratePathToWidgetUnchecked(Window.ToSharedRef(), Path))) return;
    TArray<FColor> Pixels;
    FIntVector Size;
    if (!TestTrue(TEXT("Slate renderer captured actual inspector pixels"),
        App.TakeScreenshot(Window.ToSharedRef(), Pixels, Size))) return;
    if (!TestTrue(TEXT("Rendered capture dimensions and pixels are valid"),
        Size.X > 0 && Size.Y > 0 && Pixels.Num() == Size.X * Size.Y)) return;
    bool NonUniform = false;
    for (const FColor& Pixel : Pixels) { if (Pixel != Pixels[0]) { NonUniform = true; break; } }
    if (!TestTrue(TEXT("Rendered image is not a uniform placeholder"), NonUniform)) return;
    FString Directory;
    if (!FParse::Value(FCommandLine::Get(), TEXT("DiagnosticUICaptureDir="), Directory))
    {
        Directory = FPaths::Combine(FPaths::ProjectIntermediateDir(),
            TEXT("ValidationEvidence/diagnostic_ui/captures"));
    }
    Directory = FPaths::ConvertRelativePathToFull(Directory);
    if (!TestTrue(TEXT("Task-owned capture output exists"), IFileManager::Get().MakeDirectory(*Directory, true)))
    {
        return;
    }
    TArray64<uint8> Png;
    FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Pixels), Png);
    TestTrue(*FString::Printf(TEXT("Actual inspector capture saved: %s"), FileName),
        !Png.IsEmpty() && FFileHelper::SaveArrayToFile(Png, *FPaths::Combine(Directory, FileName)));
}

void FHorizonQuestDemoDiagnosticUISpec::Define()
{
    LatentBeforeEach(FTimespan::FromSeconds(60), [this](const FDoneDelegate& Done)
    {
        bOwnsPIE = false;
        if (!TestNotNull(TEXT("Editor is available"), GEditor)
            || !TestNull(TEXT("Diagnostic tests do not take over foreign PIE"), GEditor->PlayWorld))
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
            TestTrue(TEXT("Inspector opens in the Engine-loaded neutral Demo PIE world"),
                FNeutralQuestDiagnosticPanel::Show(TestWorld.Get()));
            Done.ExecuteIfBound();
        }), *this);
    });
    AfterEach([this]()
    {
        if (InputTicker.IsValid()) FTSTicker::RemoveTicker(InputTicker);
        InputTicker.Reset();
        StepsDone.Unbind();
        Steps.Empty();
        RemoveEffectObservers();
        FNeutralQuestDiagnosticPanel::CloseWorld(TestWorld.Get());
        RequirementScope.Reset();
        RequirementObservation = FRequirementObservation{};
        OldControl.Reset();
        OldHandIn.Reset();
        OldContext.Reset();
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

    LatentIt("SelectionPhaseAndCheckedRefresh", FTimespan::FromSeconds(60), [this](const FDoneDelegate& Done)
    {
        TArray<TFunction<void()>> Actions;
        Actions.Add([this]() { Click(TEXT("ExampleDependency")); ObserveEffects(); MarkReadOnlyBaseline(); });
        Actions.Add([this]()
        {
            Click(TEXT("QuestStep"));
            const auto Data = Snapshot();
            TestEqual(TEXT("Actual input selected the required step"),
                Data.SelectedQuest.QuestRowHandle.RowName, FNeutralQuestHostModel::StepId);
            TestEqual(TEXT("Unstarted step state"), Data.QuestState, EHorizonQuestState::Init);
            TestEqual(TEXT("Accept displays required dependency blocker"), Data.Accept.Reason,
                EHorizonQuestEligibilityReason::RequiredDependencyNotSuccessful);
            TestEqual(TEXT("Dependency category is structured"), Data.Accept.Category,
                EHorizonQuestEligibilityCategory::Dependency);
            TestEqual(TEXT("Accept identifies the required prerequisite"),
                Data.Accept.BlockingQuestInfo.QuestRowHandle.RowName, FNeutralQuestHostModel::PrerequisiteId);
            TestEqual(TEXT("Complete separately displays state blocker"), Data.Complete.Reason,
                EHorizonQuestEligibilityReason::NotInProgress);
            CheckStatus(TEXT("RequiredDependencyNotSuccessful")); CheckStatus(TEXT("NeutralPrerequisite"));
            CheckStatus(TEXT("Accept")); CheckStatus(TEXT("Complete"));
            CheckReadOnly(); RememberCachedCounts();
        });
        Actions.Add([this]()
        {
            Click(TEXT("PhaseComplete"));
            TestEqual(TEXT("Actual input switches to cached Complete diagnostic"),
                Snapshot().SelectedPhase, EHorizonQuestEligibilityPhase::Complete);
            CheckCachedCounts(); CheckReadOnly();
        });
        Actions.Add([this]()
        {
            Click(TEXT("PhaseAccept")); Press(EKeys::SpaceBar);
            TestEqual(TEXT("Routed phase control keeps cached Accept selected"),
                Snapshot().SelectedPhase, EHorizonQuestEligibilityPhase::Accept);
            CheckCachedCounts(); CheckReadOnly();
        });
        Actions.Add([this]()
        {
            Click(TEXT("QuestParent"));
            TestEqual(TEXT("Actual input selects parent"), Snapshot().SelectedQuest.QuestRowHandle.RowName,
                FNeutralQuestHostModel::ParentId);
            TestTrue(TEXT("Parent checked Accept status is independently eligible"), Snapshot().Accept.Passed);
            CheckReadOnly();
        });
        Actions.Add([this]() { Click(TEXT("QuestStep")); Click(TEXT("ActionAccept")); });
        Actions.Add([this]()
        {
            if (!TestNotNull(TEXT("Checked action model"), Model())) return;
            TestTrue(TEXT("Formal action accepted the parent"), Session()->WasLastActionAccepted());
            TestTrue(TEXT("Parent is active from the checked teaching entrypoint"),
                Model()->Manager->IsQuestInProgress(Model()->ParentInfo));
            TestFalse(TEXT("Required prerequisite still blocks step acceptance"),
                Model()->Manager->IsQuestInProgress(Model()->StepInfo));
            TestTrue(TEXT("Independent gameplay event observer is active"), AcceptEffects > 0);
            TestEqual(TEXT("Activation alone grants no completion reward"), Model()->Context->GetRewardCount(), 0);
            Click(TEXT("ActionPrerequisite"));
        });
        Actions.Add([this]()
        {
            TestTrue(TEXT("Formal checked prerequisite completion succeeded"), Session()->WasLastActionAccepted());
            TestTrue(TEXT("Refreshed Accept status converges after legitimate prerequisite completion"),
                Snapshot().Accept.Passed);
            TestEqual(TEXT("Refreshed reason has no old dependency blocker"), Snapshot().Accept.Reason,
                EHorizonQuestEligibilityReason::None);
            Click(TEXT("ActionAcceptStep"));
        });
        Actions.Add([this]()
        {
            const auto Data = Snapshot();
            TestEqual(TEXT("Checked step action refreshed current state"),
                Data.QuestState, EHorizonQuestState::InProgress);
            TestEqual(TEXT("Accept now explains the active state"), Data.Accept.Reason,
                EHorizonQuestEligibilityReason::AlreadyInProgress);
            TestTrue(TEXT("Complete checked eligibility is simultaneously cached"), Data.Complete.Passed);
            MarkReadOnlyBaseline();
            const uint32 Before = FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get());
            Click(TEXT("Refresh"));
            TestEqual(TEXT("One actual Refresh input runs one pair query"),
                FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get()), Before + 1);
            CheckReadOnly(); RememberCachedCounts();
        });
        Actions.Add([this]()
        {
            Snapshot(); CheckStatus(TEXT("AlreadyInProgress")); CheckCachedCounts(); CheckReadOnly();
        });
        RunSteps(MoveTemp(Actions), Done);
    });

    LatentIt("RequirementPresentationOnDemandReadOnly", FTimespan::FromSeconds(60), [this](const FDoneDelegate& Done)
    {
        TArray<TFunction<void()>> Actions;
        Actions.Add([this]() { Click(TEXT("ExampleRequirement")); Click(TEXT("ActionAccept")); ObserveEffects(); });
        Actions.Add([this]()
        {
            if (!TestNotNull(TEXT("Requirement example model"), Model())) return;
            RequirementScope = MakeUnique<FScopedRequirementObservation>(RequirementObservation);
            auto* Row = Model()->Table->FindRow<FHorizonQuestTableRow>(
                FNeutralQuestHostModel::StepId, TEXT("UI probe"));
            if (!TestNotNull(TEXT("Transient authored step row"), Row)) return;
            // Content-only instrumentation: both probes retain the neutral continuous condition semantics.
            Row->CompleteRequirements.Reset();
            for (UClass* Class : { UHorizonQuestDemoDiagnosticUIRequirementA::StaticClass(),
                UHorizonQuestDemoDiagnosticUIRequirementB::StaticClass() })
            {
                FHorizonQuestRequirementTableData Payload;
                Payload.ItemId.DataTable = Model()->Table.Get();
                Payload.ItemId.RowName = FName(*Class->GetName());
                Payload.Amount = 7.f;
                Row->CompleteRequirements.Add(Class, Payload);
            }
            MarkReadOnlyBaseline();
            Click(TEXT("QuestStep"));
            const auto Data = Snapshot();
            TestEqual(TEXT("Completion reports the first rejected Requirement"), Data.Complete.Reason,
                EHorizonQuestEligibilityReason::RequirementRejected);
            TestEqual(TEXT("One stopped generated Requirement event dispatch"),
                RequirementObservation.TotalChecks(), 1);
            TestEqual(TEXT("Selection did not fetch presentation text"), RequirementObservation.TotalDisplays(), 0);
            TestTrue(TEXT("Display text is empty until requested"), Data.RequirementDisplayText.IsEmpty());
            CheckReadOnly(); RememberCachedCounts();
        });
        Actions.Add([this]()
        {
            Click(TEXT("PhaseComplete"));
            CheckCachedCounts(); CheckReadOnly();
        });
        Actions.Add([this]()
        {
            const auto Before = Snapshot();
            Click(TEXT("Details"));
            const auto After = Snapshot();
            TestEqual(TEXT("Presentation leaves stable core reason unchanged"), After.Complete.Reason,
                EHorizonQuestEligibilityReason::RequirementRejected);
            TestEqual(TEXT("Presentation leaves cached query count unchanged"),
                FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get()), CachedRefreshCount);
            TestEqual(TEXT("Presentation does not replay Requirement evaluation"),
                RequirementObservation.TotalChecks(), CachedCheckCount);
            TestEqual(TEXT("Only identified failing Requirement receives a display call"),
                RequirementObservation.TotalDisplays(), 1);
            TestEqual(TEXT("Presentation class matches the exact returned failing Requirement"),
                RequirementObservation.LastDisplayClass,
                static_cast<const UClass*>(Before.Complete.FailingRequirement.Get()));
            TestEqual(TEXT("Presentation receives actual invocation quest table"),
                RequirementObservation.LastDisplayQuest.QuestRowHandle.DataTable,
                Before.Complete.FailingRequirementQuestInfo.QuestRowHandle.DataTable);
            TestEqual(TEXT("Presentation receives actual invocation quest row"),
                RequirementObservation.LastDisplayQuest.QuestRowHandle.RowName,
                Before.Complete.FailingRequirementQuestInfo.QuestRowHandle.RowName);
            TestEqual(TEXT("Presentation receives exact failing payload row"),
                RequirementObservation.LastDisplayData.ItemId.RowName, Before.Complete.RequirementData.ItemId.RowName);
            TestEqual(TEXT("Presentation receives exact failing payload table"),
                RequirementObservation.LastDisplayData.ItemId.DataTable,
                Before.Complete.RequirementData.ItemId.DataTable);
            TestEqual(TEXT("Presentation receives exact failing payload amount"),
                RequirementObservation.LastDisplayData.Amount, 7.f);
            TestTrue(TEXT("Actual on-demand presentation appears in the cached visible projection"),
                After.RequirementDisplayText.Contains(TEXT("Observed presentation:")));
            CheckReadOnly(); RememberCachedCounts();
        });
        Actions.Add([this]()
        {
            Capture(TEXT("requirement-presentation.png")); Snapshot();
            CheckCachedCounts(); CheckReadOnly();
        });
        Actions.Add([this]()
        {
            Click(TEXT("PhaseAccept"));
            Click(TEXT("Details"));
            TestEqual(TEXT("Non-Requirement selected phase cannot invoke another presentation hook"),
                RequirementObservation.TotalDisplays(), CachedDisplayCount);
            CheckCachedCounts(); CheckReadOnly();
        });
        RunSteps(MoveTemp(Actions), Done);
    });

    LatentIt("ContextMismatchMetadataAndRenderCapture", FTimespan::FromSeconds(60), [this](const FDoneDelegate& Done)
    {
        TArray<TFunction<void()>> Actions;
        Actions.Add([this]() { Click(TEXT("ExampleContext")); Click(TEXT("QuestStep")); Click(TEXT("ActionAccept")); });
        Actions.Add([this]()
        {
            ObserveEffects(); MarkReadOnlyBaseline();
            Click(TEXT("PhaseComplete")); Click(TEXT("ContextWrong"));
            const auto Data = Snapshot();
            TestEqual(TEXT("Wrong diagnostic context does not alter actual active state"),
                Data.QuestState, EHorizonQuestState::InProgress);
            TestEqual(TEXT("Accept keeps its earlier state blocker"), Data.Accept.Reason,
                EHorizonQuestEligibilityReason::AlreadyInProgress);
            TestEqual(TEXT("Complete exposes the context blocker"), Data.Complete.Reason,
                EHorizonQuestEligibilityReason::ContextMismatch);
            TestEqual(TEXT("Context category is structured"), Data.Complete.Category,
                EHorizonQuestEligibilityCategory::Context);
            TestEqual(TEXT("Routed context mode selection"), Data.ContextMode, ENeutralQuestDiagnosticContext::Wrong);
            TestEqual(TEXT("One configured neutral expected context"), Data.Complete.ExpectedContexts.Num(), 1);
            if (Data.Complete.ExpectedContexts.Num() == 1)
            {
                TestEqual(TEXT("Expected context identifies the neutral Demo host"),
                    Data.Complete.ExpectedContexts[0], FSoftClassPath(UHorizonQuestDemoNeutralContext::StaticClass()));
            }
            TestEqual(TEXT("Actual context identifies the existing different-package Runtime character"),
                Data.Complete.ActualContext, FSoftClassPath(AHorizonQuestCharacter::StaticClass()));
            CheckStatus(TEXT("ContextMismatch"));
            CheckStatus(TEXT("expected_context=")); CheckStatus(TEXT("actual_context="));
            CheckReadOnly(); RememberCachedCounts();
        });
        Actions.Add([this]()
        {
            Capture(TEXT("context-mismatch.png")); Snapshot(); CheckCachedCounts(); CheckReadOnly();
        });
        Actions.Add([this]()
        {
            Click(TEXT("ContextNeutral"));
            TestTrue(TEXT("Neutral context makes checked completion eligible"), Snapshot().Complete.Passed);
            CheckReadOnly();
        });
        Actions.Add([this]()
        {
            Click(TEXT("ContextNone"));
            const auto Data = Snapshot();
            TestEqual(TEXT("Missing context retains structured mismatch reason"), Data.Complete.Reason,
                EHorizonQuestEligibilityReason::ContextMismatch);
            TestTrue(TEXT("Missing context is represented as empty, not guessed"),
                Data.Complete.ActualContext.IsNull());
            CheckReadOnly();
        });
        RunSteps(MoveTemp(Actions), Done);
    });

    LatentIt("CloseReopenAndWorldUnloadIsolation", FTimespan::FromSeconds(120), [this](const FDoneDelegate& Done)
    {
        TArray<TFunction<void()>> Actions;
        Actions.Add([this]() { Click(TEXT("ExampleRequirement")); Click(TEXT("ActionAccept")); });
        Actions.Add([this]()
        {
            if (!TestNotNull(TEXT("Close/reopen model"), Model())) return;
            const auto Window = FNeutralQuestDiagnosticPanel::GetWindow(TestWorld.Get());
            const uint64 Generation = FNeutralQuestDiagnosticPanel::GetGeneration(TestWorld.Get());
            const uint32 RefreshCount = FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get());
            TestTrue(TEXT("Repeated Show is idempotent"), FNeutralQuestDiagnosticPanel::Show(TestWorld.Get()));
            TestTrue(TEXT("Repeated Show retains one native window"),
                Window == FNeutralQuestDiagnosticPanel::GetWindow(TestWorld.Get()));
            TestEqual(TEXT("Repeated Show retains generation"),
                FNeutralQuestDiagnosticPanel::GetGeneration(TestWorld.Get()), Generation);
            TestEqual(TEXT("Repeated Show does not run another checked query"),
                FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get()), RefreshCount);
            OldControl = FNeutralQuestDiagnosticPanel::GetControl(TestWorld.Get(), TEXT("Refresh"));
            Click(TEXT("Close"));
            TestFalse(TEXT("Actual Close removes the inspector"), FNeutralQuestDiagnosticPanel::HasPanel(TestWorld));
            TestTrue(TEXT("Closing does not release the teaching session"),
                FNeutralQuestTeachingSession::HasSession(TestWorld));
            TestTrue(TEXT("Retained closed controls are disabled"), OldControl && !OldControl->IsEnabled());
            FWidgetPath OldPath;
            if (OldControl)
            {
                TestFalse(TEXT("Closed controls have no live input route"),
                    FSlateApplication::Get().GeneratePathToWidgetUnchecked(OldControl.ToSharedRef(), OldPath));
            }
            TestTrue(TEXT("Inspector reopens on the same legitimate session"),
                FNeutralQuestDiagnosticPanel::Show(TestWorld.Get()));
            TestNotEqual(TEXT("Reopen creates a fresh panel generation"),
                FNeutralQuestDiagnosticPanel::GetGeneration(TestWorld.Get()), Generation);
        });
        Actions.Add([this]()
        {
            ObserveEffects(); MarkReadOnlyBaseline();
            const uint32 Before = FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get());
            Click(TEXT("Refresh"));
            TestEqual(TEXT("Reopen has no duplicate query callbacks"),
                FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get()), Before + 1);
            CheckReadOnly();
            Press(EKeys::Escape);
            TestFalse(TEXT("Routed Escape closes the reopened inspector"),
                FNeutralQuestDiagnosticPanel::HasPanel(TestWorld));
            TestTrue(TEXT("Inspector can reopen again"), FNeutralQuestDiagnosticPanel::Show(TestWorld.Get()));
        });
        Actions.Add([this]()
        {
            if (!TestNotNull(TEXT("World-unload session"), Session()) || !TestNotNull(TEXT("Unload model"), Model()))
            {
                return;
            }
            OldWorld = TestWorld;
            OldHandIn.Reset(Session()->GetHandIn());
            OldContext.Reset(Model()->Context.Get());
            OldToken = OldHandIn->GetOperationToken();
            OldControl = FNeutralQuestDiagnosticPanel::GetControl(TestWorld.Get(), TEXT("Refresh"));
            if (OldControl)
            {
                const FGeometry& Geometry = OldControl->GetCachedGeometry();
                OldPosition = Geometry.LocalToAbsolute(Geometry.GetLocalSize() * 0.5f);
            }
            // Existing initialized Game-world isolation control, not a second loaded PIE/network peer.
            SecondaryWorld = HorizonQuestTeachingPIE::CreateSecondaryTeachingWorld();
            auto* Other = FNeutralQuestTeachingSession::FindOrCreate(SecondaryWorld);
            if (!TestNotNull(TEXT("Independent world session"), Other)) return;
            TestTrue(TEXT("Independent world uses the same formal reset"),
                Other->Perform(ENeutralQuestTeachingAction::ResetEarlyInteraction));
            TestTrue(TEXT("Independent checked interaction"), Other->Perform(ENeutralQuestTeachingAction::Interact));
            TestTrue(TEXT("Independent checked acceptance"), Other->Perform(ENeutralQuestTeachingAction::Accept));
            SecondaryToken = Other->GetHandIn()->GetOperationToken();
            TestTrue(TEXT("Independent world owns its own inspector"),
                FNeutralQuestDiagnosticPanel::Show(SecondaryWorld));
            const auto OtherWindow = FNeutralQuestDiagnosticPanel::GetWindow(SecondaryWorld);
            if (OtherWindow) OtherWindow->MoveWindowTo(OldPosition + FVector2D(64.f, 64.f));
            SecondaryRefreshCount = FNeutralQuestDiagnosticPanel::GetRefreshCount(SecondaryWorld);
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
            TestFalse(TEXT("Engine-owned unload removes the old inspector"),
                FNeutralQuestDiagnosticPanel::HasPanel(OldWorld));
            TestFalse(TEXT("Engine-owned unload releases the old session"),
                FNeutralQuestTeachingSession::HasSession(OldWorld));
            if (OldHandIn.Get())
            {
                TestFalse(TEXT("Unloaded session invalidates its operation token"),
                    OldHandIn->GetOperationToken().IsValid());
                TestFalse(TEXT("Delayed old operation cannot submit"), OldHandIn->Submit(OldToken));
                TestEqual(TEXT("World cleanup does not reward the old operation"), OldContext->GetRewardCount(), 0);
            }
            if (OldControl)
            {
                TestFalse(TEXT("Old controls are disabled after actual world cleanup"), OldControl->IsEnabled());
                FWidgetPath OldPath;
                TestFalse(TEXT("Old controls cannot route into a current session"),
                    FSlateApplication::Get().GeneratePathToWidgetUnchecked(OldControl.ToSharedRef(), OldPath));
                const TSet<FKey> Released;
                TSet<FKey> Pressed;
                Pressed.Add(EKeys::LeftMouseButton);
                FSlateApplication& App = FSlateApplication::Get();
                App.ProcessMouseMoveEvent(FPointerEvent(0u, FSlateApplication::CursorPointerIndex,
                    OldPosition, OldPosition, Released, FKey(), 0.f, FModifierKeysState()), false);
                App.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0u, FSlateApplication::CursorPointerIndex,
                    OldPosition, OldPosition, Pressed, EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
                App.ProcessMouseButtonUpEvent(FPointerEvent(0u, FSlateApplication::CursorPointerIndex,
                    OldPosition, OldPosition, Released, EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
            }
            auto* Other = FNeutralQuestTeachingSession::Find(SecondaryWorld);
            if (TestNotNull(TEXT("Unloading A preserves B"), Other))
            {
                TestTrue(TEXT("B inspector survives A cleanup"),
                    FNeutralQuestDiagnosticPanel::HasPanel(TWeakObjectPtr<UWorld>(SecondaryWorld)));
                TestEqual(TEXT("A stale input does not refresh B"),
                    FNeutralQuestDiagnosticPanel::GetRefreshCount(SecondaryWorld), SecondaryRefreshCount);
                TestEqual(TEXT("A stale input does not replace B token"),
                    Other->GetHandIn()->GetOperationToken(), SecondaryToken);
                TestEqual(TEXT("A stale input cannot reward B"), Other->GetModel()->Context->GetRewardCount(), 0);
            }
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
                TestTrue(TEXT("Engine creates a distinct fresh world"), TestWorld != OldWorld);
                TestTrue(TEXT("Fresh world opens a fresh inspector"),
                    FNeutralQuestDiagnosticPanel::Show(TestWorld.Get()));
                TArray<TFunction<void()>> Fresh;
                Fresh.Add([this]()
                {
                    if (!TestNotNull(TEXT("Fresh world has a fresh model"), Model())) return;
                    TestEqual(TEXT("Fresh session inherits no reward"), Model()->Context->GetRewardCount(), 0);
                    TestEqual(TEXT("Fresh session inherits no collection"), Session()->GetCollectedCount(), 0);
                    TestFalse(TEXT("Fresh session inherits no Archive"), Session()->HasArchive());
                    Click(TEXT("ActionAccept"));
                });
                Fresh.Add([this]()
                {
                    const uint32 Before = FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get());
                    if (OldHandIn.Get())
                    {
                        TestFalse(TEXT("Old callback cannot operate in the fresh session"),
                            OldHandIn->Submit(OldToken));
                    }
                    TestEqual(TEXT("Old callback cannot refresh the fresh inspector"),
                        FNeutralQuestDiagnosticPanel::GetRefreshCount(TestWorld.Get()), Before);
                    TestEqual(TEXT("Old callback cannot reward the fresh session"),
                        Model()->Context->GetRewardCount(), 0);
                    TestNotEqual(TEXT("Fresh checked operation has a distinct token"),
                        Session()->GetHandIn()->GetOperationToken(), OldToken);
                    ObserveEffects(); MarkReadOnlyBaseline();
                    Click(TEXT("Refresh")); CheckReadOnly();
                });
                RunSteps(MoveTemp(Fresh), Done);
            }), *this);
        }));
    });
}
#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
