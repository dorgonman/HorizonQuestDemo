---
id: HR-BUG-0005
uid: 019fe4f7-d38f-700c-b105-65389c628e30
type: Bug
title: Honor HorizonQuest debug tile force setting
state: Ready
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
updated: 2026-08-09
external:
  {}
links:
  relates:
    - HR-BUG-0004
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

UHorizonQuestDebugTileView exposes BlueprintReadWrite bForce but its click handler always calls TriggerQuest with true, so designers cannot disable forced transitions.

# Goal

Make debug-tile clicks honor the configured bForce value.

# Non-Goals / Do Not

Do not include this UI lifecycle change in HR-BUG-0004, redesign the debug view, or alter quest trigger semantics.

# Approach

Pass bForce from the tile view and add the narrowest widget-level regression that distinguishes checked and forced transitions.

# Acceptance Criteria

With bForce=false the debug tile does not bypass quest checks; with bForce=true it does; the widget compiles and relevant HorizonQuest automation passes.

# Risks / Dependencies

UMG widget rebuild and click delegates may require a dedicated Slate-capable automation fixture, so this item remains queued outside the current runtime wave.

# Worklog

2026-08-09 13:21 [agent=codex] Created item; Duplicate admission: query=HorizonQuestDebugTileView bForce TriggerQuest hardcoded true; scope=HorizonQuestDemo; candidates=none; read=none; decision=create; override=false; rationale=No matching product item was found by exact Markdown search; native FTS is unavailable because the product chunks DB is absent.
2026-08-09 13:22 [agent=codex] Updated Ready fields: Context, Goal, Non-Goals / Do Not, Approach, Acceptance Criteria, Risks / Dependencies
2026-08-09 13:24 [agent=codex] Bug origin: last_good=none, first_bad=600a318999032403c56d587fc014a2bba607e49c, suspect=600a318999032403c56d587fc014a2bba607e49c (reason: the debug tile introduced configurable bForce while click paths always forced quest transitions; later helper consolidation preserved hardcoded true), evidence=git blame/git show.
2026-08-09 13:24 [agent=codex] Intent Preflight - Active item: HR-BUG-0005; intent stack: active Bug only, no parent documented; local goal: honor debug tile bForce; Do Not: do not widen HR-BUG-0004 or redesign the debug UI; planned approach: pass bForce and establish a Slate-capable click regression; stop condition: no stable widget lifecycle fixture is available. Queued outside the current runtime implementation wave.
2026-08-09 13:24 [agent=codex] State: Proposed -> Ready: Ready and queued for a separate widget-lifecycle wave; not included in current implementation.
2026-08-09 13:54 [agent=codex] Relation added: relates HorizonQuestDemo:HR-BUG-0004
2026-08-09 14:04 [agent=codex] Queued follow-up publication verified: ticket_commit=56054e7f10832d1d6aceee473dde0ead85742bf3; remote_publication=origin/personal/dorgon/horizonquest-event-force-contracts@56054e7f10832d1d6aceee473dde0ead85742bf3; relates=HR-BUG-0004; implementation_commit=none. State remains Ready for a separate UMG lifecycle wave.
