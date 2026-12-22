<!-- PARITY:AUTO -->| PORTED  | 23,436 / 55,438 (42.3%) |
| REAL_GAP| 31,949 (57.6%) — no N/A |
|  ├ DA-4 stubs | 223 |
|  └ Genuine gaps | 31,726 |
| PARTIAL | 53 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 43 PASS / 99 (43.4%) · 43/99 ported match · INFORMATIVE 43/99 · 0 placeholder-only gates are not evidence · 0/0 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-22T05:36:40Z from live scanner + watercup oracle — do not edit by hand._<!-- /PARITY:AUTO -->

# Checkpoint 77 — CP77/v104: AG10 shell_hooks: reset_for_tests + iter_configured_hooks ported — 10/11 (91%)

## Changes
- `shell_hooks_reset_for_tests()` — clears hooks config array without deregistering from hook registry (port of Python shell_hooks.py:reset_for_tests)
- `shell_hooks_iter_configured()` — parses hooks: block from a config JSON object (port of Python shell_hooks.py:iter_configured_hooks)

## Evidence
- `src/agent/shell_hooks.c:626-644` — both function implementations
- `include/hermes_hooks.h:196-205` — header declarations

## Impact
- **AG10:** 8/11 -> 10/11 (91%) — only `register_from_config` remains
- **Build:** Clean, 0 errors. Tests: 4/4 pass
