---
name: skill-authoring
description: "Create and patch Hermes Agent skills without breaking a live skill file."
version: 1.0.0
author: Hermes Agent
license: MIT
---

# Skill authoring

## When to use

You are creating a new skill, or changing an existing `SKILL.md` from a normal
turn or from a background review turn.

## Background review whitelist

A background review turn allows: `read_file`, `search_files`, `skill_view`,
`skills_list`, `skill_manage`, and the memory tool. It denies `patch`,
`write_file` and `tool_call`. If you see:

```
Background review denied non-whitelisted tool: patch
```

do not retry `patch`. Switch to `skill_manage(action='patch', ...)`.

## Stale-patch guard

`skill_manage(action='patch')` refuses a patch whose `old_text` does not match
the current `SKILL.md` ("Refusing background curator patch ... content has
changed"). Read the current file first (`skill_view` or `read_file`), copy the
exact current span into `old_text`, and then call `skill_manage`.

## Small edits

Prefer one `skill_manage` call with the smallest span that fixes the problem.
