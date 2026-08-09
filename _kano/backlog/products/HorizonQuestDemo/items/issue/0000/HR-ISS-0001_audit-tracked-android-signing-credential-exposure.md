---
id: HR-ISS-0001
uid: 019fe4b8-7f80-7005-9e18-5ef79f9d5774
type: Issue
title: Audit tracked Android signing credential exposure
state: Blocked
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
    []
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

Tracked Android configuration contains non-empty credential-like signing and file-server fields. Values must not be copied into backlog or reports.

# Goal

Determine ownership, rotate exposed values, and move credentials to approved secret injection or untracked local configuration.

# Non-Goals / Do Not

Do not reveal credential values, rotate without owner coordination, or change runtime configuration during the current runtime-fix wave.

# Approach

Confirm credential owners and consumers, establish a secure replacement source, rotate affected values, remove tracked secrets, and verify with secret scanning plus the affected Android build path.

# Acceptance Criteria

Credential owners approve rotation, affected values are rotated, no live credentials remain tracked, secret scanning passes, and the affected Android path is validated.

# Risks / Dependencies

Rotation can break signing or remote file access without owner coordination and a verified replacement source.

# Worklog

2026-08-09 12:12 [agent=codex] Created item; Duplicate admission: query=Android signing credentials SecurityToken DefaultEngine.ini; scope=HorizonQuestDemo; candidates=none; read=none; decision=create; override=false; rationale=No matching product item was found by exact Markdown search; native FTS was unavailable because the product chunks DB is absent.
2026-08-09 12:12 [agent=codex] Updated Ready fields: Context, Goal, Non-Goals / Do Not, Approach, Acceptance Criteria, Risks / Dependencies
2026-08-09 12:13 [agent=codex] State: Proposed -> Blocked: Blocked pending credential-owner and secure rotation-source decisions; this does not block the scoped runtime fixes.
