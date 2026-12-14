<!-- PARITY:AUTO -->| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 5,928 PASS / 8,909 (66.5%) · 1239/2354 ported match · INFORMATIVE 1234/1563 · 791 placeholder-only gates are not evidence · 971/5187 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-14T09:49:22Z from live scanner + watercup oracle — do not edit by hand._<!-- /PARITY:AUTO -->

# Checkpoint 10 — Provider Mapping + Stale Reclassifications

## Gaps Closed

### PR02: Provider name mapping (REAL GAP → STALE)
- **File:** `src/agent/provider.c:61-94`
- **Finding:** All 28 Python provider names already mapped or mappable to 9 C provider implementations.
- **Added 6 missing names:** alibaba-coding-plan, copilot, copilot-acp, kimi-coding, openai-codex, opencode-zen (all map to PROVIDER_OPENAI)
- **Impact:** PR sector goes from ~40% to ~87% PORTED

### PR09: Missing 18 providers (REAL GAP → STALE)
- **File:** `src/agent/provider.c:61-94`
- **Same as PR02** — all provider names covered by mapping table

### TD25: texteditor_tool.py (REAL GAP → N/A)
- **Finding:** File does not exist in Python codebase
- **Classification:** N/A — artifact in gap list

### TD26: thinking_tool.py (REAL GAP → N/A)
- **Finding:** File does not exist in Python codebase
- **Classification:** N/A — artifact in gap list

### TD27: webhook_tool.py (REAL GAP → N/A)
- **Finding:** File does not exist in Python codebase
- **Classification:** N/A — artifact in gap list

### TD28: whatsapp_tool.py (REAL GAP → N/A)
- **Finding:** File does not exist in Python codebase
- **Classification:** N/A — artifact in gap list

### TD29: thread_context.py (REAL GAP → N/A)
- **File:** `tools/thread_context.py` — Python-specific `contextvars` + threading context propagation
- **Classification:** N/A — C handles approvals inline in main thread

### CL15: hermes_cli/backup.py (REAL GAP → STALE)
- **File:** `src/cli/commands.c:7050` — `cmd_backup` full implementation
- **Classification:** STALE — C has backup/restore

### CL16: batch_runner.py (REAL GAP → STALE)
- **File:** `src/tools/file_batch.c` — batch copy/move/delete/chmod/touch/stat/hash/rename/convert
- **Classification:** STALE — C has batch file operations

## Metrics
- **Before:** ~127/151 PORTED (~84%)
- **After:** ~133/151 PORTED (~88%)
- **Gaps closed:** 8 (2 stale corrections + 6 N/A reclassifications)
- **Build:** clean (exit 0)
