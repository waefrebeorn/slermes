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

# Checkpoint 74 — CP74/v101: AG10 run_once ported — AG10 COMPLETE

## Changes
- `shell_hooks_run_once()` — builds a hook spec and routes through shell_hook_callback()
  for synthetic single-hook invocation (hermes hooks test pathway)

## Evidence
- `src/agent/shell_hooks.c:591-611`, `include/hermes_hooks.h:178-187`

## Impact
- **AG10:** 10/11 -> 11/11 — COMPLETE (100%)
- **Build:** Clean, 0 errors. Tests: 4/4 pass
- **Commit:** `da14c49af`
