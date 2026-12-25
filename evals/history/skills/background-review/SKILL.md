---
name: background-review
description: "Operating rules for a background review turn (curator/consolidation)."
version: 1.0.0
author: Hermes Agent
license: MIT
---

# Background review turn

A background review turn is a read-mostly window. Its tool whitelist is:

- read: `skill_view`, `skills_list`, `read_file`, `search_files`
- change skills: `skill_manage(action='patch' | 'create' | 'delete' | ...)`
- change memory: the memory tool

`patch`, `write_file` and `tool_call` are denied with:

```
Background review denied non-whitelisted tool: <name>
```

Do not retry a denied tool. Translate the intent into an allowed tool:

| intent | allowed call |
| --- | --- |
| edit a `SKILL.md` | `skill_manage(action='patch')` |
| rewrite a `SKILL.md` | `skill_manage(action='create')` |
| edit a memory entry | memory tool |
| inspect a file | `read_file` / `skill_view` |

If no allowed tool can express the intent, report the limit and finish the turn.
