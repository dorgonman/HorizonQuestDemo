---
id: HR-BUG-0002
uid: 019fe4b8-7a94-7000-8b18-4a21c3b47ba3
type: Bug
title: Fail closed when quest acceptance inputs are null
state: Review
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
created: 2026-08-09
updated: 2026-08-09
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

UHorizonQuestLibrary::IsQuestAcceptable initializes its result to true and breaks on a null manager or graph, causing invalid inputs to be accepted.

# Goal

Reject missing quest manager or quest graph inputs while preserving valid-input behavior.

# Non-Goals / Do Not

Do not redesign quest acceptance, completion, persistence, or quest graph traversal behavior.

# Approach

Fail closed at input validation and add direct regression tests for null manager and null graph inputs.

# Acceptance Criteria

A null manager returns false, a null graph returns false, valid acceptance behavior remains covered, and the HorizonQuest automation suite passes.

# Risks / Dependencies

Existing callers may unknowingly depend on fail-open behavior; focused automation and existing acceptance coverage must remain green.

# Worklog

2026-08-09 12:12 [agent=codex] Created item; Duplicate admission: query=IsQuestAcceptable null QuestGraph fail closed; scope=HorizonQuestDemo; candidates=none; read=none; decision=create; override=false; rationale=No matching product item was found by exact Markdown search; native FTS was unavailable because the product chunks DB is absent.
2026-08-09 12:12 [agent=codex] Updated Ready fields: Context, Goal, Non-Goals / Do Not, Approach, Acceptance Criteria, Risks / Dependencies
2026-08-09 12:13 [agent=codex] Bug origin: last_good=none, first_bad=600a318999032403c56d587fc014a2bba607e49c, suspect=600a318999032403c56d587fc014a2bba607e49c (reason: function introduced with bResult=true and null-input early breaks), evidence=git history/git blame.
2026-08-09 12:13 [agent=codex] Intent Preflight - Active item: HR-BUG-0002. Intent stack: no parent; relates to HR-TSK-0005. Local goal: fail closed for missing quest manager or graph. Do Not: no acceptance or persistence redesign. Planned approach: initialize the result false and add two direct null-input assertions. Stop conditions: valid acceptance regression or broader caller contract conflict.
2026-08-09 12:13 [agent=codex] Relation added: relates HorizonQuestDemo:HR-TSK-0005
2026-08-09 12:13 [agent=codex] State: Proposed -> InProgress: Starting the scoped fail-closed input fix and regression coverage. [Ready gate validated]
2026-08-09 12:45 [agent=codex] Implementation and validation: changed Source/HorizonQuest/Private/HorizonQuestLibrary.cpp and Source/HorizonQuest/Private/Test/HorizonQuest.spec.cpp. UE 5.8 HorizonQuestDemoEditor build succeeded. Standalone null-input automation succeeded=1 failed=0 notRun=0; full Plugin.HorizonQuest prefix succeeded=13 failed=0 notRun=0. git diff --check passed. implementation_commit=3951f5d; implementation_branch=personal/dorgon/horizonquest-runtime-hardening; remote_publication=origin/personal/dorgon/horizonquest-runtime-hardening; nested_gitlink=HorizonQuestDemo/Plugins/HorizonQuest@3951f5d.
2026-08-09 12:45 [agent=codex] Do Not Compliance - Task completion: OK, fail-closed initialization and two direct assertions only. Parent alignment: OK, relates to HR-TSK-0005. Non-Goals checked: no acceptance, completion, persistence, or traversal redesign. Intent amendments resolved: OK. Validation evidence: UE editor build plus 1/1 focused and 13/13 full automation. Limitations: Blocked convergence: branch=personal/dorgon/horizonquest-runtime-hardening; reason=requires review and merge into release_5.8.0 plus parent gitlink convergence; next=review plugin branch and demo pointer.
2026-08-09 12:45 [agent=codex] State: InProgress -> Review: Implementation, focused regression coverage, full automation, commit, and remote branch are ready for review; release-branch and parent-pointer convergence remain pending.
2026-08-09 12:49 [agent=codex] Post-push delivery evidence: demo_delivery_commit=a3870c0; demo_remote_publication=origin/personal/dorgon/horizonquest-runtime-hardening; nested_gitlink=Plugins/HorizonQuest@3951f5d; plugin remote branch contains implementation commits f666f3b and 3951f5d. Review status is retained because release_5.8.0, demo main, and the outer Horizon root gitlink have not converged.
