---
id: HR-TSK-0008
uid: 01a0255c-8014-7008-a556-65d02695bc47
type: Task
title: Converge HorizonQuestDemo in outer Horizon root and close delivered review wave
state: Blocked
priority: P2
parent: ~
duplicate_of: ~
owner: sisyphus
area: general
iteration: backlog
work_intent: implementation
execution_mode: ~
result_contract: ~
evidence_requirement: ~
follow_up_policy: ~
no_go_or_defer_policy: ~
intent.author: ~
intent.source: ~
intent.owner: ~
intent.rationale: ~
intent.reviewers:
  []
intent.provenance_refs:
  []
intent.conflicts_with:
  []
intent.supersedes:
  []
created: 2026-08-22
updated: 2026-08-22
external:
  {}
links:
  relates:
    - HR-BUG-0001
    - HR-BUG-0002
    - HR-BUG-0003
    - HR-BUG-0004
    - HR-BUG-0005
    - HR-BUG-0006
    - HR-TSK-0005
  blocks:
    []
  blocked_by:
    []
decisions:
  []
tags:
  []
---

# Context

HorizonQuestDemo origin/main 7016ecaf contains completed HR-TSK-0006 and HR-TSK-0007, records Build/Base 616d788f and Plugins/HorizonQuest b73f28a, and plugin main contains the implementations for HR-BUG-0001 through HR-BUG-0006. The outer Horizon root still records HorizonQuestDemo 58671d8 and its current checkout is dirty and diverged across unrelated products. HR-TSK-0005 and HR-BUG-0001 through HR-BUG-0006 remain in Review only because outer-root convergence and refreshed closure evidence are missing.

# Goal

Converge the outer Horizon root to an authoritative HorizonQuestDemo main commit through an isolated pointer-only change, refresh existing validation and reachability evidence, then close HR-TSK-0005 and HR-BUG-0001 through HR-BUG-0006 with append-only audit evidence.

# Non-Goals / Do Not

Do not reuse or mutate stale HR-TSK-0004; touch the dirty outer-root checkout; change unrelated gitlinks; modify Build/Base source or its 616d788f pin; modify HorizonQuest plugin runtime, tests, or b73f28a pin; change the 300-second automation budget; absorb shared provider-startup or required-coverage-identity ownership; rotate credentials; correct license text; repack or publish releases; or change Jenkins flows.

# Intent Amendments

Intent Drift Finding:
- drift detected: yes
- resolution ticket created: HR-TSK-0009
- correction must execute from resolution ticket
- drift type: stale architecture

# Approach

Create an isolated outer-root worktree from the intended clean integration ref. Verify the red condition that the outer root records HorizonQuestDemo 58671d8. Advance only the HorizonQuestDemo gitlink to 7016ecaf or a controlled descendant that preserves Build/Base 616d788f and Plugins/HorizonQuest b73f28a. Require a one-gitlink diff, review, publication, and reachability from outer main. After convergence, rerun the existing HorizonQuest full 18/18 required-evidence path without changing contracts, verify implementation reachability for HR-BUG-0001 through HR-BUG-0006, verify HR-TSK-0005 through HR-BUG-0001 and HR-BUG-0002, append exact outer/product/plugin SHAs, close eligible Review items, and refresh views through kob.

# Acceptance Criteria

1. A clean isolated outer-root branch changes only the HorizonQuestDemo gitlink from 58671d8 to 7016ecaf or a documented controlled descendant. 2. The converged product commit preserves Build/Base 616d788f and Plugins/HorizonQuest b73f28a. 3. The pointer commit is published and reachable from outer main with no unrelated gitlink or file changes. 4. Existing HorizonQuest validation passes with 18 succeeded, zero warnings, failures, not-run, or in-process tests, required evidence passed, and the 300-second automation contract unchanged. 5. Plugin-main reachability and ticket-specific evidence for HR-BUG-0001 through HR-BUG-0006 are refreshed. 6. HR-TSK-0005 is proven resolved through converged HR-BUG-0001 and HR-BUG-0002. 7. Append-only worklogs record exact outer, product, and plugin SHAs; eligible Review items and this task move to Done; views refresh successfully. 8. HR-TSK-0004 remains stale Proposed history, HR-ISS-0001 and HR-ISS-0002 remain Blocked, and shared provider-startup and required-coverage-identity ownership remain separate.

# Risks / Dependencies

The outer root main is ahead 30 and behind 4 in the dirty operator checkout, so using it can mix unrelated work; isolation and a pointer-only diff are mandatory. Remote main may advance and invalidate the integration base. Any failed test, required-evidence failure, nested-pin mismatch, non-pointer diff, need to alter shared/runtime/release scope, or inability to preserve append-only backlog history is a stop condition requiring re-plan rather than force.

# Worklog

2026-08-22 01:26 [agent=sisyphus] Created item; Duplicate admission: query=outer root HorizonQuestDemo gitlink convergence close delivered review wave; scope=HorizonQuestDemo; candidates=HR-TSK-0005,HR-BUG-0001,HR-BUG-0002,HR-BUG-0003,HR-BUG-0004,HR-BUG-0005,HR-BUG-0006; read=HR-TSK-0005,HR-BUG-0001,HR-BUG-0002,HR-BUG-0003,HR-BUG-0004,HR-BUG-0005,HR-BUG-0006; decision=create; override=true; rationale=Existing Review items own completed plugin fixes or drift resolution; none owns isolated outer-root pointer convergence plus coordinated append-only closeout.
2026-08-22 01:27 [agent=sisyphus] Updated Ready fields: Context, Goal, Non-Goals / Do Not, Approach, Acceptance Criteria, Risks / Dependencies
2026-08-22 01:27 [agent=sisyphus] State: Proposed -> Ready: Ready for isolated outer-root pointer convergence and coordinated closeout after no-drift preflight.
2026-08-22 01:27 [agent=sisyphus] [model=openai/gpt-5.6-sol] Intent Preflight: no drift; handoff allowed. This Task is intentionally root-scoped because the local HorizonQuestDemo backlog has no outer-workspace parent item. Current authority is HorizonQuestDemo origin/main 7016ecaf with Build/Base 616d788f and Plugins/HorizonQuest b73f28a; outer root currently records HorizonQuestDemo 58671d8. HR-TSK-0004 is stale history and excluded. HUP-BUG-0021, HUP-BUG-0023, HR-ISS-0001, and HR-ISS-0002 remain separate. Stop on any non-pointer outer diff, unrelated dirty-work dependency, nested-pin mismatch, validation failure, or need to widen shared/runtime/release scope.
2026-08-22 01:27 [agent=sisyphus] [model=openai/gpt-5.6-sol] Relation added: relates HorizonQuestDemo:HR-TSK-0005 [idempotency_key=hr-tsk-0008-rel-0005]
2026-08-22 01:27 [agent=sisyphus] [model=openai/gpt-5.6-sol] Relation added: relates HorizonQuestDemo:HR-BUG-0001 [idempotency_key=hr-tsk-0008-rel-bug0001]
2026-08-22 01:28 [agent=sisyphus] [model=openai/gpt-5.6-sol] Relation added: relates HorizonQuestDemo:HR-BUG-0002 [idempotency_key=hr-tsk-0008-rel-bug0002]
2026-08-22 01:28 [agent=sisyphus] [model=openai/gpt-5.6-sol] Relation added: relates HorizonQuestDemo:HR-BUG-0003 [idempotency_key=hr-tsk-0008-rel-bug0003]
2026-08-22 01:28 [agent=sisyphus] [model=openai/gpt-5.6-sol] Relation added: relates HorizonQuestDemo:HR-BUG-0004 [idempotency_key=hr-tsk-0008-rel-bug0004]
2026-08-22 01:28 [agent=sisyphus] [model=openai/gpt-5.6-sol] Relation added: relates HorizonQuestDemo:HR-BUG-0005 [idempotency_key=hr-tsk-0008-rel-bug0005]
2026-08-22 01:28 [agent=sisyphus] [model=openai/gpt-5.6-sol] Relation added: relates HorizonQuestDemo:HR-BUG-0006 [idempotency_key=hr-tsk-0008-rel-bug0006]
2026-08-22 01:28 [agent=sisyphus] State: Ready -> InProgress: [model=openai/gpt-5.6-sol] Execution start. Prior no-drift Intent Preflight recorded parent chain absence (root-scoped), HR-TSK-0004 excluded as stale history, HUP-BUG-0021/HUP-BUG-0023/HR-ISS-0001/HR-ISS-0002 unchanged, and HorizonQuestDemo origin/main 7016ecaf accepted as current authority. User explicitly authorized go. Scope limited to isolated outer-root HorizonQuestDemo gitlink convergence from 58671d8 to 7016ecaf (or controlled descendant preserving Build/Base 616d788f and Plugins/HorizonQuest b73f28a) plus append-only closure of HR-TSK-0005 and HR-BUG-0001..0006. Stop on any non-pointer outer diff, unrelated dirty-work dependency, nested-pin mismatch, validation failure, or need to widen shared/runtime/release scope. [Ready gate validated]
2026-08-22 01:28 [agent=sisyphus] [model=openai/gpt-5.6-sol] Intent Drift Finding: authorized pointer-only outer convergence is impossible on the refreshed remote lineage. Git archaeology evidence: outer origin/main@2d54d302 and local main@3dd03c59 have no merge-base; no workspace-bearing remote ref exists. The remote lineage contains only README.md and SaleReport, so adding HorizonQuestDemo would be a structural addition rather than a pointer update. Oracle verdict D requires explicit human approval before any scope revision to product-only closeout. Prohibited without that approval: force-push, unrelated-history merge, workspace replay, and structural gitlink addition. Blocked pending explicit human approval.
2026-08-22 01:28 [agent=sisyphus] State: InProgress -> Blocked: Blocked: authorized pointer-only outer convergence is impossible; explicit human approval is required before any scope revision.
2026-08-22 01:28 [agent=sisyphus] Intent Drift Finding recorded; resolution ticket created: HR-TSK-0009.
