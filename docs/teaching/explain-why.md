# Why can't I accept or complete this quest?

The Demo's **Explain Why** inspector consumes the plugin's structured eligibility
API. It does not duplicate quest rules or change the existing DebugTile force and
trigger controls. Those controls are progression operations, not diagnostic
queries. This inspector is a small adjacent Demo panel, not a visual debugger.

## Open the inspector

Open `/Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap` and start Play In Editor.
Enter `HorizonQuestDemo.ExplainWhy show` in the game console, or open the existing
teaching panel and choose **Explain Why**. `HorizonQuestDemo.ExplainWhy close`,
**Close inspector (Esc)**, or Escape closes the inspector without resetting the
teaching attempt. Reopening preserves that attempt. Ending the world releases
the panel and session. There are no new binary assets or persisted quest data.

Select **Parent**, **Step**, **Prerequisite**, or **Optional** where available.
The summary shows the selected quest's current state and both Accept and
Complete results. **Inspect Accept** and **Inspect Complete** select the cached
phase-specific metadata. They do not query again. Selection, changing query
context, and **Refresh both phases** explicitly obtain a new snapshot; painting
the panel does not evaluate eligibility. An external state change requires a
refresh. Sample actions below the metadata are explicitly mutating actions.

## Requirement example

1. Choose **Reset Requirement example**, then **Accept parent**.
2. Select **Step**, then **Inspect Complete**. Completion is blocked by the
   collection Requirement. Read its stable reason/category, class, actual hook
   quest identity, and authored payload.
3. Choose **Requirement details** to request presentation text from only the
   Requirement identified by that cached result. Empty presentation text does
   not remove the structured reason or class identity.
4. Choose **Collect one** three times. The checked teaching entrypoint refreshes
   the inspector after each action. The quest becomes eligible but does not
   complete merely because it is eligible.
5. Choose **Explicit hand-in**. This is the existing checked submission action,
   not part of the diagnostic API. It completes the quest and grants one reward.

## Dependency example

1. Choose **Reset dependency example**, then **Accept parent**.
2. Select **Step** and **Inspect Accept**. The result identifies the incomplete
   prerequisite as the blocking quest.
3. Choose **Complete prerequisite**, then **Accept dependent step**. These use
   the existing checked teaching actions; the inspector only refreshes their
   results. Optional content remains an independent authored choice.

## Context example

1. Choose **Reset context example**. This creates transient content with explicit
   Accept/Complete context expectations; the original five teaching examples
   retain their previous content and identities.
2. Select **Parent**, **Inspect Accept**, then **Wrong package**. Read
   `ContextMismatch` and the expected/actual class paths. **No context** is a
   separate missing-context example. Changing query context does not accept a
   quest or alter the context used by the checked sample actions.
3. Choose **Neutral**, then **Accept parent**. Inspect Complete with
   **Wrong package** to see a completion-phase context blocker after the state
   precondition has passed.

The current plugin compares context class **package names**, not exact class
identity. Two classes in the same package are therefore not necessarily a
wrong-context pair. The Demo uses an existing interface-bearing actor from the
different plugin package; it is transient, hidden, collision-disabled and owned
by the inspector. Closing the inspector destroys only that owned actor.

## Read the result correctly

- `Reason` is a stable machine-readable enum ID. `Category` groups the blocker.
  Localized `FText` from a Requirement is presentation only, not a reason ID.
- Results describe the **first blocker** in the existing evaluation order, not
  every unmet condition. Requirement-map order is not a priority contract.
  Later legacy checks can still execute after that blocker is recorded.
- Missing/invalid input and state preconditions can block before dependency,
  Requirement or context checks. Inspect the relevant phase and refresh after
  changing state.
- An overridden manager query can return an opaque result with
  `DetailsSupported=false`; the inspector does not bypass that override or
  introspect arbitrary Blueprint logic.
- The diagnostic API does not dispatch Accept/Complete or rewards. Authored
  Requirement, query and presentation hooks can themselves have side effects;
  diagnostics cannot enforce their purity. Details does not call
  `CheckRequirement` again and never changes the cached stable reason.
- A session reset invalidates an older snapshot. Refresh before requesting its
  presentation. Metadata and presentation strings are bounded for display.

## Verification boundary

The four named `Game.HorizonQuestDemo.DiagnosticUI` cases separately exercise
real Slate-routed input, cached projection/presentation, wrong-context metadata
and render capture, and close/reopen/world-unload isolation. The exact report
guard rejects missing, failed, renamed or stale cases. See the revision-bound
[0029 execution audit](../audits/HQST-TSK-0029.md) for actual results and source,
binary and report pins. The existing five BDD IDs and their generated blocks are
not reclassified or promoted by this diagnostic tutorial.

This page is an operator walkthrough. Human mouse/keyboard smoke, OS-physical
input, visual-regression comparison and exhaustive Blueprint introspection are
not certified by automated routed input or a screenshot.
