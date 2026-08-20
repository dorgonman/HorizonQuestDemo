---
id: HR-TSK-0007
uid: 01a01e51-9397-7002-80bd-e421a504ccf8
type: Task
title: Separate HorizonQuest provider startup allowance from the 300-second automation budget
state: Done
priority: P2
parent: ~
duplicate_of: ~
owner: codex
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
created: 2026-08-20
updated: 2026-08-20
external:
  {}
links:
  relates:
    - HR-TSK-0006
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

HR-TSK-0006 intentionally established a 300-second HorizonQuest automation budget through HorizonQuestDemoTest.Config.MaxDuration and .kano test.timeout_seconds.full. That item is Done and its original contract must remain intact.

Retained Microsoft CodeCoverage evidence shows that Gauntlet starts this clock before automationReady. The cold run reached automationReady at 273.667 seconds and exited 152 at 324.742 seconds without an authoritative completed result; the unchanged repeat reached automationReady at 216.378 seconds and completed 18/18 at 276.363 seconds.

Shared Build/Base main dd1ab8ca9d2ef687664741f2e91bc840b047df56 provides provider-startup telemetry and an outer startup timeout whose boundary is automationReady. The shared provider-startup owner intentionally excludes HorizonQuest product C# changes, so it cannot prevent the inner product MaxDuration clock from expiring. A product-owned endpoint is required to preserve 300 seconds for automation while optionally adding a separately supplied startup allowance to the total Gauntlet ceiling.

# Goal

Keep the default and post-ready HorizonQuest automation budget exactly 300 seconds while allowing an explicit, bounded provider-startup allowance to extend only the total Gauntlet MaxDuration ceiling.

# Non-Goals / Do Not

Do not replace 300 with a larger unconditional timeout or expose a generic MaxDuration override. Do not modify suite filters, ExecCmds, AdditionalCommandLine, routing, HorizonQuest plugin runtime or tests, .kano test.timeout_seconds.full, shared Build/Base source or gitlink, coverage.required policy, provider SLA, or invocation classification. Do not infer or publish an SLA from the retained cold/warm pair, run concurrent UAT jobs, clear global provider caches, or absorb shared provider-startup or required-identity scope.

# Approach

Define the 300-second automation budget as a named constant in HorizonQuestDemoTest.cs. Read the explicit Gauntlet test parameter named CoverageStartupAllowanceSeconds with a zero default, and reject duplicate definitions. Reject negative, malformed, or overflowing values before editor-role launch with a stable sanitized diagnostic. Set Config.MaxDuration exactly once to the checked sum of the fixed automation budget and explicit startup allowance. Keep the existing HorizonQuest routing contract for structural and .kano invariants. Add a small product-owned net10 behavior contract that references the real Automation project and Epic Gauntlet assemblies, invokes the private calculation seam through reflection, and exercises default, positive, boundary, duplicate, malformed, negative, parse-overflow, and checked-overflow cases without launching UAT, Editor, or a coverage provider. Pass the value only through the existing KANOBUILD_GAUNTLET_EXTRA_ARGS / -testparam route; do not change shared Build/Base. Hand the endpoint to the shared provider-startup owner for SLA, invocation classification, and sequential matrix validation.

# Acceptance Criteria

1. Omitting CoverageStartupAllowanceSeconds or setting it to 0 produces Config.MaxDuration=300.
2. A valid positive allowance S produces Config.MaxDuration=300+S using checked arithmetic.
3. Duplicate, negative, malformed, and overflowing inputs fail closed before editor/provider-role launch with a stable sanitized diagnostic.
4. .kano test.timeout_seconds.full remains 300; suite filter, ExecCmds, routing, test count, and coverage identity behavior remain unchanged.
5. The structural contract verifies the named 300-second budget, single-value enforcement, validation, checked addition, and exactly one Config.MaxDuration assignment. A no-UAT behavior contract invokes the actual production helper with Epic Params and proves absent=300, 0=300, 60=360, the exact Int32 boundary, and the exact sanitized exception for duplicate, negative, empty, malformed, checked-overflow, and parse-overflow inputs.
6. The HorizonQuest automation project and behavior contract compile, and all relevant product contracts pass.
7. Only product C# and product-owned contract files change; plugin runtime/tests, shared Build/Base source/gitlink, coverage.required policy, provider SLA, and invocation classification do not change.
8. Completion records the exact product commit for the shared provider-startup owner to consume in its sequential provider matrix.

# Risks / Dependencies

The outer provider-startup timeout and inner allowance can diverge; the shared provider-startup owner must record and compare both values per matrix row. An unbounded override could hide automation hangs, so only the named startup allowance with checked integer arithmetic is allowed. Cold/warm classification remains owned by the shared v2 contract. UAT is singleton-sensitive and downstream live rows require unique artifact roots. External ownership: this product endpoint blocks closure of the shared provider-startup work and relates to a separate required-identity concern; the local HorizonQuest backlog cannot encode those cross-product structural links, so their exact IDs remain in duplicate-admission and Worklog evidence.

# Worklog

2026-08-20 16:37 [agent=codex] Created item; Duplicate admission: query=HorizonQuest provider startup allowance 300-second automation MaxDuration automationReady; scope=HorizonQuestDemo,horizon-unreal-pipeline; candidates=HR-TSK-0006,HUP-BUG-0021,HUP-BUG-0023,HUP-BUG-0018; read=HR-TSK-0006,HUP-BUG-0021,HUP-BUG-0023,HUP-BUG-0018; decision=create; override=true; rationale=HR-TSK-0006 owns the fixed 300-second product contract and is Done. HUP-BUG-0021 owns provider startup telemetry, SLA, classification, and matrix work while explicitly excluding product C#. HUP-BUG-0023 owns required coverage identity, and HUP-BUG-0018 owns routing. None owns the HorizonQuest product-side bounded startup allowance endpoint.
2026-08-20 16:38 [agent=codex] Updated Ready fields: Context, Goal, Non-Goals / Do Not, Approach, Acceptance Criteria, Risks / Dependencies
2026-08-20 16:38 [agent=codex] Relation added: relates HorizonQuestDemo:HR-TSK-0006
2026-08-20 16:39 [agent=codex] State: Proposed -> Ready: Ready gate, duplicate review, local relation, product-only scope, and external HUP ownership boundaries are verified.
2026-08-20 16:39 [agent=codex] Intent Preflight: no drift; handoff allowed. The Task is intentionally root-scoped because the local HorizonQuest backlog has no cross-product parent authority. HR-TSK-0006 is the local discovery relation; HUP-BUG-0021 owns provider SLA/classification/matrix and is externally blocked by this product endpoint, while HUP-BUG-0023 remains a separate identity-policy concern. Planned source scope is only HorizonQuestDemoTest.cs plus the existing product routing contract. Stop on any need to alter Build/Base, plugin code, routing, the 300-second .kano timeout, or provider policy.
2026-08-20 16:39 [agent=codex] State: Ready -> InProgress: Starting the Ready-gated product-only startup-allowance endpoint and static contract; no live UAT or SLA selection is authorized in this slice. [Ready gate validated]
2026-08-20 16:47 [agent=codex] Updated Ready fields: Context, Non-Goals / Do Not, Approach, Acceptance Criteria, Risks / Dependencies
2026-08-20 16:52 [agent=codex] Updated Ready fields: Approach, Acceptance Criteria
2026-08-20 16:59 [agent=codex] Review-driven validation refinement: the grep-only routing contract plus successful compile could false-pass if parsed allowances were overwritten before calculation. Expand the product-owned test scope from the existing shell contract to one tiny net10 behavior fixture project and runner. The fixture references the real Automation project and Epic Params, invokes the private calculation seam, and launches no UAT, Editor, or provider. Goal, production boundary, Do Not rules, and external ownership remain unchanged.
2026-08-20 16:59 [agent=codex] Updated Ready fields: Approach, Acceptance Criteria
2026-08-20 17:09 [agent=codex] Post-refinement intent preflight: no drift. The added net10 behavior fixture is product-owned validation required to prevent a static-contract false pass; it changes no production boundary beyond the already authorized C# helper, launches no UAT, Editor, or coverage provider, and preserves all Do Not rules and external ownership boundaries.
2026-08-20 17:10 [agent=codex] Implementation and validation: implementation_commit=b69ee38485af32eb42f8f96246a097e83eb2a333; exact_scope=Build/Script/HorizonQuestDemo.Automation/HorizonQuestDemoTest.cs, Build/Script/contracts/horizonquest_gauntlet_routing_contract_test.sh, and Build/Script/contracts/HorizonQuestDemo.Automation.Contract/{.gitignore,HorizonQuestDemo.Automation.Contract.csproj,Program.cs}. The product node now rejects duplicate startup allowances, parses one invariant non-negative Int32 value, and checked-adds it to the unchanged 300-second automation budget with one stable sanitized AutomationException diagnostic. Validation PASS: build_compile_automation_project against installed UE 5.8; horizonquest_gauntlet_routing_contract_test.sh; net10 behavior contract with real Gauntlet.Params and the matrix absent=300, 0=300, 60=360, max-safe=Int32.MaxValue, plus negative, empty, malformed, checked-overflow, parse-overflow, and duplicate rejection; KOB Ready, 13/13 UUIDv7, and link validation including views; git diff --check; independent code, delivery, and validation reviews approved with no blockers. Generated bin/ and obj/ remain ignored. No UAT, Editor, or provider process was launched because this slice validates product pre-launch budgeting without selecting a cold/repeat SLA. Do Not Compliance: PASS - no Build/Base source or gitlink, plugin runtime/tests, semantic routing ownership, coverage identity policy, sibling/outer gitlinks, Jenkins, release, archive ZIP, or CI-script directory was changed.
2026-08-20 17:10 [agent=codex] State: InProgress -> Review: Implementation, product behavior contract, installed UE 5.8 Automation compile, Ready gates, and independent review are complete; product-main convergence remains before closure.
2026-08-20 17:13 [agent=codex] Branch convergence: target=main; implementation_commit=b69ee38485af32eb42f8f96246a097e83eb2a333; review_delivery_commit=7c294482d488905505b8397333c24deaa0735d98; reachable_from_target=true; remote_publication=origin/main@7c294482d488905505b8397333c24deaa0735d98; integration_remote=origin/codex/hr-tsk-0007-startup-budget@7c294482d488905505b8397333c24deaa0735d98; preserved_gitlinks=Build/Base@616d788f753ef97044146440a7983e13def743cb,Plugins/HorizonQuest@b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5; zero_new_merge_commits=true; kog_converge_state=none; target_worktree_clean=true. Do Not Compliance: PASS - no shared Build/Base source or gitlink, plugin runtime/tests, routing owner, coverage identity policy, sibling/outer gitlinks, Jenkins, release, archive ZIP, or CI-script directory was changed. Validation remains PASS: installed UE 5.8 Automation project compile, product routing contract, net10 production-helper behavior matrix, KOB Ready/UID/link gates, git diff check, and three independent reviews. No UAT was required for this pre-launch parameter contract. Limitations/follow-ups: shared cold/repeat SLA and provider matrix remain HUP-BUG-0021; HorizonQuest required-identity adoption remains separate under HUP-BUG-0023.
2026-08-20 17:13 [agent=codex] State: Review -> Done: Acceptance, validation, publication, and zero-merge product-main convergence are complete; the shared cold/repeat SLA matrix and required-identity adoption remain separate follow-ups.
2026-08-20 17:13 [agent=codex] Nested pointer evidence: nested_gitlink=Build/Base@616d788f753ef97044146440a7983e13def743cb; nested_gitlink=Plugins/HorizonQuest@b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5; both pointers are unchanged from the accepted product base and clean in the converged main worktree; parent_gitlink_change=false.
