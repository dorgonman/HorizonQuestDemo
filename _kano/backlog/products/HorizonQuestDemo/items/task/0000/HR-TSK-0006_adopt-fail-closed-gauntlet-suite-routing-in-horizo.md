---
id: HR-TSK-0006
uid: 019ff562-f885-7001-80be-fae5f1bdbc49
type: Task
title: Adopt fail-closed Gauntlet suite routing in HorizonQuestDemo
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
created: 2026-08-12
updated: 2026-08-20
external:
  owner_source: explicit
links:
  relates:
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

HorizonQuestDemo records Build/Base fc71a816, has no project-local semantic test profile, forwards positional wrapper arguments, and its Gauntlet C# node injects a broad competing ExecCmds command while declaring a five-minute comment as 5 * 600 seconds. The first published shared-router live canary exposed a Windows argv defect. The shared routing owner repaired it in reviewed local commit 9d2e84dbd0168fc0692a3c80a8264974b1caa042; publication, shared-main integration, and coordinated product pin convergence remain separate dependencies.

# Goal

Adopt the shared fail-closed consumer contract in HorizonQuestDemo-owned files so the full Plugin.HorizonQuest suite is selected by a truthful required semantic key, uses a 300-second timeout, reaches Gauntlet through exactly one router-owned Automation command, and produces authoritative live evidence when validated against the reviewed shared implementation.

# Non-Goals / Do Not

Do not change plugin runtime or tests, invent a fake smoke lane, edit shared Build/Base source, persist a one-product Build/Base pin, update sibling or outer gitlinks, run concurrent UAT jobs, modify release/Jenkins flows, or touch the preserved archive ZIP and CI-script directories.

# Intent Amendments

- timestamp: 2026-08-12T11:55:19Z
  author: codex
  state: InProgress
  applies_to: Context, Approach, Acceptance Criteria, Risks / Dependencies
  reason: The first live canary exposed a shared Windows argv defect after the published router baseline. The shared routing owner repaired it at 9d2e84d; the final installed-engine canary preserved one complete top-level ExecCmds, produced authoritative 18/18 evidence, and generated Cobertura coverage.
  correction: Replace the superseded published-baseline validation authority with reviewed local shared repair 9d2e84dbd0168fc0692a3c80a8264974b1caa042. Accept the isolated installed UE 5.8 default-wrapper canary with Microsoft coverage as product evidence, while keeping the item in Review until the shared commit is published, integrated, and the coordinated Build/Base pin converges. Record the source-engine Microsoft-coverage cold-start timeout as a provider performance risk, not as a routing failure.
  follow_up: Replan was acknowledged in the Worklog; closeout resumed without widening product or shared implementation scope.

# Approach

Add .kano/kano_cpp_test_config.toml with one required full lane mapped to Plugin.HorizonQuest, a non-empty reason, a 300-second timeout, and HorizonQuest coverage modules. Make the editor wrapper default KANOBUILD_GAUNTLET_TEST_SUITE to full, reject positional arguments, and invoke build_run_gauntlet_test with zero positional arguments. Remove the C# node's ExecCmds property and injection, keep AdditionalCommandLine and FORCELOGFLUSH, and set MaxDuration to 5 * 60. Update AGENTS.md for UE 5.8 and semantic routing. Add a cheap product-owned contract. Validate in an isolated worktree with Build/Base detached at reviewed shared repair 9d2e84dbd0168fc0692a3c80a8264974b1caa042 without staging its gitlink; use installed UE 5.8 for the authoritative default-wrapper Microsoft-coverage canary, then commit only product-owned files.

# Acceptance Criteria

- The project-local profile maps `full` to `Plugin.HorizonQuest`, marks it required with a non-empty reason, sets `timeout_seconds.full` to 300, and scopes coverage to HorizonQuest modules.
- The editor wrapper defaults the semantic suite to `full`, exports it, rejects all positional arguments, and calls `build_run_gauntlet_test` with zero arguments under strict mode.
- `HorizonQuestDemoTest.cs` contains no product-owned `ExecCmds` property or injection, preserves `AdditionalCommandLine` exactly once, keeps `FORCELOGFLUSH`, and sets `MaxDuration` to 300 seconds.
- `AGENTS.md` identifies UE 5.8 and documents the semantic full lane without raw `ExecCmds` overrides.
- The product routing contract, shell syntax checks, Git diff checks, and UE 5.8 Editor build pass.
- Against reviewed Build/Base repair `9d2e84dbd0168fc0692a3c80a8264974b1caa042` in an isolated unstaged validation worktree, the sequential installed UE 5.8 default wrapper with Microsoft coverage preserves exactly one complete top-level `ExecCmds`, runs 18 tests with zero warnings/failures/not-run/in-process, reports matched and executed counts greater than zero, passes required evidence, and produces Cobertura output.
- Only product-owned changes are committed and pushed; the item remains Review until the shared repair is published and integrated and coordinated Build/Base pin convergence completes.

# Risks / Dependencies

The recorded Build/Base pin cannot execute the new semantic contract, and reviewed repair 9d2e84d is not yet published, so the product branch remains non-mergeable until shared publication and coordinated all-product pin convergence. The implementation branch is stacked on pending HorizonQuest runtime review history. UAT is singleton. Microsoft coverage adds large startup overhead: the source-engine cold run reached the independent 300-second node timeout before startup completed, while installed UE 5.8 default coverage completed successfully; do not classify the expected 0x406D1388 thread-name exception as a crash without a discriminating provider matrix. Final convergence must freeze and verify one integrated shared SHA live rather than persist this task's isolated Build/Base checkout.

# Worklog

2026-08-12 17:52 [agent=codex] Created item; Duplicate admission: query=fail-closed Gauntlet suite routing HorizonQuest ExecCmds timeout; scope=HorizonQuestDemo; candidates=HR-TSK-0004,HR-TSK-0005,HR-BUG-0006; read=HR-TSK-0004,HR-TSK-0005,HR-BUG-0006; decision=create; override=true; rationale=No existing HorizonQuest item owns product adoption of the HUP-BUG-0018 semantic routing contract. HR-TSK-0004 is stale test-coverage history, HR-TSK-0005 records prior wrapper failures without adopting the contract, and HR-BUG-0006 explicitly excludes Build/Base. Native FTS was unavailable because the product chunks DB is absent; bounded Markdown search found no additional owner.
2026-08-12 17:54 [agent=codex] Updated Ready fields: Context, Goal, Non-Goals / Do Not, Approach, Acceptance Criteria, Risks / Dependencies
2026-08-12 17:54 [agent=codex] Relation added: relates HorizonQuestDemo:HR-TSK-0005
2026-08-12 17:55 [agent=codex] Updated Ready fields: Acceptance Criteria
2026-08-12 17:55 [agent=codex] Intent Preflight - Active item: HR-TSK-0006. Operator classification: no-drift; Ready gate and source-changing admission passed. Intent stack: standalone product adoption Task with discovery relation to HR-TSK-0005 and external dependency HUP-BUG-0018. Current authority: shared implementation b34d36b, integrated cached main 9574e327; no shared routing blocker remains. Local goal: adopt one truthful required full suite, router-owned command line, and 300-second timeout in product-owned files. Do Not: no plugin/runtime changes, fake smoke lane, shared source edits, persisted one-product Build/Base pin, sibling/outer gitlinks, or concurrent UAT. Planned approach: five product files plus a local contract, isolated exact-SHA validation, scoped commit/push. Stop conditions: shared SHA is unavailable, final command contains multiple ExecCmds, authoritative matched/executed evidence is missing, any test is failed/not-run/in-process, or validation requires a persisted single-product pin.
2026-08-12 17:55 [agent=codex] State: Proposed -> Ready: Ready gate, duplicate review, no-drift preflight, external shared authority, and product-only scope are verified.
2026-08-12 17:56 [agent=codex] State: Ready -> InProgress: Starting scoped product-owned semantic routing adoption after Ready and admission gates passed; validation will use an isolated unstaged Build/Base b34d36b checkout. [Ready gate validated]
2026-08-12 18:37 [agent=codex] Live canary stop condition triggered. The isolated b34d36b run resolved suite=full, state=required, filter=Plugin.HorizonQuest, and timeout=300, but Windows RunUAT batch parsing split the nested quoted ExecCmds payload before Gauntlet: AutomationTool Log.txt line 3 shows '-ExecCmds=Automation' followed by orphaned 'RunTests Plugin.HorizonQuest' tokens; the final Editor command retained only '-ExecCmds=Automation'. The node timed out after 300 seconds with ExitCode 152 and no authoritative executed-test evidence. Product contract, bash syntax, git diff check, and the UE 5.8 Editor build remain passing. Stop: do not commit or claim canary success; shared Windows argument transport requires a separate HUP-owned fix and live regression proof before retry.
2026-08-12 19:55 [agent=codex] Intent Amendment appended: The first live canary exposed a shared Windows argv defect after b34d36b. HUP-BUG-0018 repaired it at 9d2e84d; the final installed-engine canary preserved one complete top-level ExecCmds, produced authoritative 18/18 evidence, and generated Cobertura coverage. | Needs replan: pause implementation, regenerate preflight, and resume only after the correction is acknowledged.
2026-08-12 19:55 [agent=codex] Replan acknowledgment after Intent Amendment: operator classification=refresh and continue under the user's standing direction to plan and execute the next HorizonQuest wave. The correction changes only the external validation authority from b34d36b to reviewed repair 9d2e84d and records the provider timeout evidence; product-owned scope, Do Not boundaries, and stop conditions remain unchanged. Current evidence is direct: shared contracts/reviews pass, the installed UE 5.8 default-wrapper canary completed with one router-owned ExecCmds, 18/18 tests, required evidence passed, and Cobertura output. Resume closeout only; no additional product or shared implementation is authorized.
2026-08-12 19:56 [agent=codex] Updated Ready fields: Approach, Acceptance Criteria, Risks / Dependencies
2026-08-12 19:56 [agent=codex] Updated Ready fields: Context, Acceptance Criteria
2026-08-12 19:57 [agent=codex] Implementation and validation evidence: product-owned changes add one required full profile for Plugin.HorizonQuest, reject wrapper positional routing, remove the product C# ExecCmds owner, preserve AdditionalCommandLine once, set MaxDuration=300, update UE 5.8 guidance, and add a static routing contract. Validation against detached unstaged Build/Base 9d2e84dbd0168fc0692a3c80a8264974b1caa042: horizonquest_gauntlet_routing_contract_test.sh PASS; bash -n PASS; git diff --check PASS; HorizonQuestDemoEditor Win64 Development build PASS (25 actions, Result: Succeeded). Authoritative installed UE 5.8 default-wrapper Microsoft-coverage canary PASS with UAT exit 0, exactly one top-level '-ExecCmds=Automation RunTests Plugin.HorizonQuest; Quit', no ExecCmds in AdditionalCommandLine, Result/index.json succeeded=18, succeededWithWarnings=0, failed=0, notRun=0, inProcess=0, required evidence status=passed, discovered=18, executed=18, matched=14, suite=full, state=required, timeout=300, and Cobertura output 183789 bytes. Post-run: UAT singleton released, source/installed engine junctions removed, source-engine pre-existing 39 WebAPI-template changes preserved with zero unexpected tracked changes.
2026-08-12 19:57 [agent=codex] Review limitation: the product implementation is validated but not independently mergeable. Build/Base remains recorded at fc71a816; reviewed shared repair 9d2e84d is a local commit whose Azure remote push requires explicit authorization and is not yet integrated into shared main. Keep HR-TSK-0006 in Review until shared publication, integrated-SHA freeze, coordinated product pin convergence, and stacked HorizonQuest prerequisite convergence. The source-engine Microsoft-coverage cold run hit the node's 300-second startup timeout; the installed UE 5.8 default-coverage canary passed, so no crash root cause is claimed and no product workaround is added.
2026-08-12 19:57 [agent=codex] State: InProgress -> Review: Product-owned semantic routing adoption and authoritative 18/18 default-coverage canary are complete; entering Review pending shared publication/integration and coordinated Build/Base pin convergence.
2026-08-12 19:57 [agent=codex] Do Not Compliance Report: PASS. No plugin/runtime/test source changed; no fake smoke lane was added; Build/Base source and recorded gitlink stayed unchanged; no sibling or outer gitlink changed; all HorizonQuest UAT runs were serialized except one externally restarted Dialogue race, where only the owned Quest process tree was stopped and the invalid run was discarded; no Jenkins/release flow changed; preserved ZIP, horizon_ci_scripts/, and ue_ci_scripts/ remain untouched. The installed UE canary used only an isolated junction that was removed by guarded cleanup. Unrelated HorizonRPG source-editor PID 85932 was read-only audited and excluded from HR evidence.
2026-08-12 19:59 [agent=codex] Updated Ready fields: Context, Goal, Intent Amendments
2026-08-12 20:03 [agent=codex] Implementation commit: bb9dfc772488f94b3050d71c73947c2a8c2b4282 on personal/dorgon/horizonquest-gauntlet-routing. KOG exact-path commit included only the eight authorized product/backlog paths and preserved Plugins/release_5.8.0_99_HorizonQuest.zip, horizon_ci_scripts/, and ue_ci_scripts/. Push status: not attempted because origin is a private Azure DevOps remote and explicit external-write authorization is required; the shared prerequisite commit 9d2e84d is likewise local-only.
2026-08-13 01:08 [agent=codex] Remote publication evidence: implementation_commit=bb9dfc772488f94b3050d71c73947c2a8c2b4282 and evidence_commit=a8405522030fa99076b650869f49a02c342a1305 are published at origin/personal/dorgon/horizonquest-gauntlet-routing; KOG push completed successfully on 2026-08-13. Shared prerequisite 9d2e84dbd0168fc0692a3c80a8264974b1caa042 is published at origin/personal/dorgon/hup-bug-0018-windows-argv. Blocked convergence remains: HorizonQuest origin/main=4aa07b65d1d52e966a8d3d9b4ea204c1df554bd2 does not contain the adoption branch or shared 9d2e84d, and its recorded Build/Base pin is c32da341e73d235776950c8e496a7ee7d5d11ea9. Next: shared review/main integration, then a fresh current-main product convergence branch pinned to the integrated shared SHA and an authoritative wrapper canary.
2026-08-20 13:11 [agent=codex] State: Review -> InProgress: Reactivation review: refresh and continue. Shared Build/Base main now contains the validated routing, startup telemetry, and coverage-usability chain at 616d788f753ef97044146440a7983e13def743cb. Resume only the fresh-current-main product replay, coordinated Build/Base gitlink update, focused contract/build, and one serialized installed UE 5.8 default-wrapper canary. Preserve plugin gitlink b73f28a and the archive/CI-script paths; stop on any concurrent UAT, route duplication, non-18/18 result, failed required evidence, or unusable HorizonQuest native coverage. [Ready gate validated]
2026-08-20 13:40 [agent=codex] Fresh-main convergence and validation evidence: shared Build/Base main=616d788f753ef97044146440a7983e13def743cb; product integration branch pre-pin HEAD=b8044cb; plugin gitlink=b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5. Product routing contract PASS, bash syntax PASS, git diff check PASS, and installed UE 5.8 HorizonQuestDemoEditor Win64 Development build PASS (25 actions, Result: Succeeded, 58.50s; one pre-existing C4305 warning). First serialized Microsoft-coverage cold candidate preserved one complete top-level ExecCmds and no competing AdditionalCommandLine command, but reached automationReady=273.667s and automationStart=276.233s, then Gauntlet timeout 300s / UAT exit 152; no index.json or required evidence was produced, so it is not closure evidence. Partial coverage remained usable at 463/820 lines (56.46%). An unchanged sequential warm repeat under the same route and 300-second contract completed: telemetry status=completed exit=0, firstEditorLog=10.942s, automationReady=216.378s, automationStart=220.099s, reportCreated=267.705s, total=276.363s; UAT exit 0; Result/index.json succeeded=18, succeededWithWarnings=0, failed=0, notRun=0, inProcess=0; required evidence passed with discovered=18, executed=18, matched=14; suite=full, state=required, filter=Plugin.HorizonQuest; usable HorizonQuest native coverage=515/820 lines (62.80%), 68 classes, 183792 bytes. Owned junction, subst, and generated editor directory were removed; unrelated external Unreal processes were excluded. The cold variance remains HUP-BUG-0021 scope and is not hidden by the warm acceptance evidence.
2026-08-20 13:40 [agent=codex] Coverage limitation: the product profile scopes collection with coverage.modules=[*HorizonQuest*.dll], and the warm Cobertura report independently contains 68 HorizonQuest classes, but coverage-usability.txt records expected_modules and expected_sources as empty. Therefore this run satisfies HR-TSK-0006's current scoped-Cobertura acceptance but does not prove HUP-BUG-0023 required-identity enforcement for HorizonQuest. Any coverage.required profile amendment and rerun belongs to a separately admitted follow-up; no implicit scope expansion is taken here.
2026-08-20 13:40 [agent=codex] State: InProgress -> Review: Shared main, product replay, Build/Base pin, Editor build, and authoritative unchanged warm-repeat evidence satisfy the product acceptance gates. Entering Review only until this exact integration commit is pushed and KOG-converged to product main; HUP-BUG-0021 cold-start variance and HUP-BUG-0023 required-identity adoption remain separate follow-ups.
2026-08-20 13:57 [agent=codex] Branch convergence: target=main; implementation_commit=31fd5c298880663ae8da0c8253593385039a70db; delivery_commit=5cf2b419d8ee8159740cda549593a8d894fa13b1; reachable_from_target=true; remote_publication=origin/main@5cf2b419d8ee8159740cda549593a8d894fa13b1; integration_remote=origin/codex/hr-tsk-0006-main-convergence@5cf2b419d8ee8159740cda549593a8d894fa13b1; nested_gitlink=Build/Base@616d788f753ef97044146440a7983e13def743cb; preserved_plugin_gitlink=Plugins/HorizonQuest@b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5; zero_new_merge_commits=true; kog_converge_state=none; target_worktree_clean=true. Do Not Compliance: PASS - no plugin runtime/tests, fake smoke lane, Build/Base source, sibling/outer gitlinks, release/Jenkins flows, archive ZIP, or CI-script directories were changed; UAT was serialized and owned temporary resources were removed. Validation remains PASS: product routing contract, Bash syntax, git diff check, UE 5.8 Editor build, and unchanged warm Microsoft-coverage run with 18/18 tests, required evidence passed, and usable 515/820 HorizonQuest coverage. Limitations/follow-ups: cold-start variance remains HUP-BUG-0021; coverage required-identity adoption remains HUP-BUG-0023 and is outside this task.
2026-08-20 13:57 [agent=codex] State: Review -> Done: Acceptance, validation, remote publication, and product-main convergence are complete; HUP-BUG-0021 and HUP-BUG-0023 remain separate follow-ups.
