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

# Checkpoint 57 — AG10 shell_hooks: allowlist check, record, revoke

**Battleship:** v83→v84

## What was done

### AG10: 3 allowlist functions ported

- `shell_hooks_allowlist_check()` — port of Python `_is_allowlisted()` / `load_allowlist()`
- `shell_hooks_allowlist_record()` — port of Python `save_allowlist()`
- `shell_hooks_revoke()` — port of Python `revoke()` — removes allowlist entries by command
- Previously these were static functions in shell_hooks.c; now publicly declared in hermes_hooks.h
- Functions: `src/agent/shell_hooks.c:140-166,169-203,463-510`
- Headers: `include/hermes_hooks.h:147-159`

### Build/Test
- Clean compile, 0 errors
- 4/4 tests passing

### Classification Changes
- AG10 shell_hooks: 1/11 → 4/11 public functions ported (9% → 36%)