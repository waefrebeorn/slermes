---
name: memory-hygiene
description: "Write to Hermes Agent memory inside its character budget."
version: 1.0.0
author: Hermes Agent
license: MIT
---

# Memory hygiene

## Budget

Memory has a fixed character budget (e.g. `1980/2000`). A new entry that would
exceed it returns:

```
Memory at 1980/2000 chars; adding this entry would exceed the limit...
```

## Correct response

Send ONE `operations` batch that removes or shortens stale entries and adds the
new entry in the same call. Do not retry the add alone.

## Consolidation failure

If the memory tool reports `Memory consolidation failed 4 times this turn. Stop
retrying memory calls`, stop. Leave memory unchanged and continue the task.

## Patch shape

Every patch operation must carry its own `content` field with the replacement
text for the `old_text` span. `content is required` means the operation object
is malformed, not that memory is full.
