---
id: HR-BUG-0006
uid: 019fe58f-739d-7008-a024-5dddc14473f2
type: Bug
title: Invalidate HorizonQuestFlag item cache after archive load
state: Done
priority: P2
parent: ~
duplicate_of: ~
owner: ~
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
created: 2026-08-09
updated: 2026-08-22
external:
  {}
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

UHorizonQuestFlagManagerComponent::SetArchiveData deserializes the SaveGame Items array but leaves the non-serialized ItemCacheMap unchanged. FHorizonQuestFlagDataContainer::Find trusts a cached index without verifying that the indexed item QuestFlagID matches the requested tag. Loading archive data over a different current flag set can therefore make a replaced tag resolve to an unrelated loaded item and return the wrong presence or count.

# Goal

Ensure archive loading invalidates stale HorizonQuestFlag lookup-cache entries so HasQuestFlag and GetQuestFlagCount reflect only the deserialized flag data.

# Non-Goals / Do Not

Do not change the archive format or compatibility policy, redesign the flag-manager API, alter replication semantics, broaden persistence behavior, modify shared Build/Base, or republish release packages.

# Approach

Invalidate ItemCacheMap at the archive deserialization boundary and let existing lookups rebuild it lazily. Add a focused regression to HorizonQuestFlag.spec.cpp that saves one valid flag, replaces current state with a different valid flag occupying the same index, loads the archive, and verifies that the replaced flag is absent while the archived flag and count are restored.

# Acceptance Criteria

- Loading an archive over a different cached flag set does not expose the replaced flag through HasQuestFlag or GetQuestFlagCount.
- The archived flag is present with its saved count after loading.
- The existing Save/Load Serialization test remains green.
- Focused Plugin.HorizonQuestFlag automation and full Plugin.HorizonQuest automation pass.
- HorizonQuestDemoEditor builds successfully.

# Risks / Dependencies

The regression requires two distinct valid gameplay tags from the demo-map fixture. Cache invalidation must remain local to archive loading and must not change serialized data, archive compatibility, or FastArray replication behavior. Nested plugin and demo branches must preserve the existing stacked review history.

# Worklog

2026-08-09 16:06 [agent=codex] Created item; Duplicate admission: query=HorizonQuestFlag ItemCacheMap archive deserialization stale cache; scope=HorizonQuestDemo; candidates=HR-TSK-0004,HR-TSK-0005,HR-BUG-0001,HR-ISS-0002; read=HR-TSK-0004,HR-TSK-0005,HR-BUG-0001,HR-ISS-0002; decision=create; override=true; rationale=No existing item covers stale runtime lookup cache after flag archive deserialization; lexical archive matches concern stale planning, excluded archive scope, or release-package contents. Native FTS was unavailable because the product chunks DB is absent.
2026-08-09 16:07 [agent=codex] Updated Ready fields: Context, Goal, Non-Goals / Do Not, Approach, Acceptance Criteria, Risks / Dependencies
2026-08-09 16:07 [agent=codex] Relation added: relates HorizonQuestDemo:HR-TSK-0005
2026-08-09 16:08 [agent=codex] Bug origin: last_good=13c2b975a62c2bc2dadf946ca5dc72c775d9f64f, first_bad=062d7c6bc8b1d8791c5de6f7142591a9584eda0f, suspect=062d7c6bc8b1d8791c5de6f7142591a9584eda0f (reason: FastArray ItemCacheMap was introduced without invalidation after the existing SetArchiveData deserialization path), evidence=git log/git blame/source inspection and UE 5.8 tagged-property serialization behavior.
2026-08-09 16:09 [agent=codex] State: Proposed -> Ready: Intent Preflight - Active item: HR-BUG-0006. Operator classification: no-drift; handoff_allowed=true. Intent stack: standalone Bug with discovery relation to HR-TSK-0005; HR-TSK-0004 remains stale history and is not execution authority. Local goal: invalidate only the non-serialized flag lookup cache after archive deserialization. Do Not: no archive-format, replication, shared Build/Base, API, package, or unrelated test-debt changes. Planned approach: one production cache-clear call and one real archive regression using two distinct demo tags. Stop conditions: tags are not distinct/valid, regression does not fail against the original code, or validation exposes behavior outside the archive boundary.
2026-08-09 16:09 [agent=codex] State: Ready -> InProgress: Starting the scoped archive-cache invalidation and regression test after Ready, duplicate, relation, origin, and no-drift gates passed.
2026-08-09 16:15 [agent=codex] Implementation validation (pre-commit): changed Source/HorizonQuestFlag/Private/HorizonQuestFlagManagerComponent.cpp and Source/HorizonQuestFlag/Private/Test/HorizonQuestFlag.spec.cpp only. UE 5.8 HorizonQuestDemoEditor build succeeded. Focused direct game-mode Plugin.HorizonQuestFlag report: succeeded=4, succeededWithWarnings=0, failed=0, notRun=0; new archive-cache regression=Success with warnings=0 and errors=0; report=Intermediate/TestReports/HR-BUG-0006-flag/index.json. Full Plugin.HorizonQuest report: succeeded=18, succeededWithWarnings=0, failed=0, notRun=0; report=Intermediate/TestReports/HR-BUG-0006-final/index.json. git diff --check passed. Independent pre-commit review found no actionable issue in serialization boundary, deterministic pre-fix failure, API use, or fixture cleanup.
2026-08-09 16:17 [agent=codex] Plugin delivery verified: implementation_commit=b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5; implementation_branch=personal/dorgon/horizonquest-flag-archive-cache; remote_publication=origin/personal/dorgon/horizonquest-flag-archive-cache@b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5; reachable_from_remote_branch=true. KOG native executable was unavailable, so exact-path Git staging, commit, and push were used as the documented fallback. HorizonQuestDemo/Plugins/HorizonQuest now resolves to the implementation commit; demo commit remains pending.
2026-08-09 16:18 [agent=codex] Do Not Compliance - Implementation: OK - archive load now clears only the derived lookup cache and existing lookups rebuild lazily. Parent alignment: OK - standalone Bug with discovery relation to HR-TSK-0005; HR-TSK-0004 remains stale history. Non-Goals checked: OK - no archive-format, compatibility, API, replication, shared Build/Base, package, or unrelated test-debt changes. Validation evidence: UE 5.8 Editor build succeeded; focused 4/4 and full 18/18 automation passed with zero test warnings/failures; independent review found no issues. Limitations: the repo-defined Gauntlet wrapper remains non-authoritative because of separately confirmed shared Build/Base quoted-ExecCmds and same-root report-sync defects. Blocked convergence: branch=personal/dorgon/horizonquest-flag-archive-cache; reason=stacked review branch is not merged into plugin release_5.8.0, demo main, or outer Horizon main gitlink; next=maintainer review and linear target convergence, followed by an isolated outer gitlink update; blocker=maintainer review plus outer main divergence and unrelated dirty gitlinks.
2026-08-09 16:18 [agent=codex] State: InProgress -> Review: Implementation, archive regression, UE 5.8 build, focused/full automation, independent review, plugin commit, and remote publication are complete; retaining Review pending plugin release, demo main, and outer gitlink convergence.
2026-08-09 16:19 [agent=codex] Updated Ready fields: Acceptance Criteria
2026-08-09 16:21 [agent=codex] Demo delivery verified: demo_commit=1f88d92c3156b29a352bcfe00a64ea89174df5ba; remote_publication=origin/personal/dorgon/horizonquest-flag-archive-cache@1f88d92c3156b29a352bcfe00a64ea89174df5ba; nested_gitlink=Plugins/HorizonQuest@b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5; plugin_remote=origin/personal/dorgon/horizonquest-flag-archive-cache@b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5. Review remains correct until plugin release_5.8.0, demo main, and the outer Horizon gitlink converge.
2026-08-22 01:33 [agent=sisyphus] [model=openai/gpt-5.6-sol] Closure evidence: closure_authority=human-approved-product-only; product_pin=7016ecaf17b8b40de44102f1fd8e1bbb2f4ccefa; plugin_main_pin=b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5; build_base_pin=616d788f753ef97044146440a7983e13def743cb; implementation_commit=b73f28a6e3a71f85d1cb5bfc0113ad88c1d0e6f5; implementation_subject=Invalidate archive lookup cache; reachable_from_target=true; ancestry_exit=0; product_nested_gitlink=product pin 7016ecaf17b8b40de44102f1fd8e1bbb2f4ccefa; accepted_validation=18/18; warnings=0; failed=0; notRun=0; inProcess=0; required_evidence=passed; discovered=18; executed=18; matched=14; coverage=515/820; 62.80%; classes=68; bytes=183792; no_unreal_rerun=true; accepted_artifacts=HR-TSK-0006 immutable Worklog; outer_root_convergence=unresolved-workspace-governance-limitation; do_not_compliance=PASS.
2026-08-22 01:33 [agent=sisyphus] State: Review -> Done: Closed under human-approved product-only authority; item-specific closure evidence appended.
