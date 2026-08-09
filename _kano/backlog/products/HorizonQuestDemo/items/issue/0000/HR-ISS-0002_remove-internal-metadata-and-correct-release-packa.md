---
id: HR-ISS-0002
uid: 019fe4b8-83f5-7002-8c75-a02743874419
type: Issue
title: Remove internal metadata and correct release package license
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

The inspected HorizonQuest release archive contains internal .kano metadata, and the tracked GenericGraph license notice is malformed and inconsistent.

# Goal

Exclude internal metadata and ship authoritative, correct third-party license text in future HorizonQuest packages.

# Non-Goals / Do Not

Do not repack, publish, or invent licensing text before package ownership and authoritative license wording are confirmed.

# Approach

Confirm package and licensing owners, obtain authoritative notice text, exclude internal paths in the packaging flow, regenerate the archive, and add an archive-content assertion.

# Acceptance Criteria

The package contains no internal .kano paths, the third-party notice is authoritative and well-formed, the archive-content assertion passes, and the corrected package is reviewed before publication.

# Risks / Dependencies

Incorrect license text creates compliance risk; repackaging can publish unintended files unless content checks are deterministic.

# Worklog

2026-08-09 12:12 [agent=codex] Created item; Duplicate admission: query=release package internal .kano metadata GenericGraph license; scope=HorizonQuestDemo; candidates=none; read=none; decision=create; override=false; rationale=No matching product item was found by exact Markdown search; native FTS was unavailable because the product chunks DB is absent.
2026-08-09 12:12 [agent=codex] Updated Ready fields: Context, Goal, Non-Goals / Do Not, Approach, Acceptance Criteria, Risks / Dependencies
2026-08-09 12:13 [agent=codex] State: Proposed -> Blocked: Blocked pending authoritative licensing text and release-package ownership; do not repack or publish meanwhile.
