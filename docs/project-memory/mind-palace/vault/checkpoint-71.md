<!-- PARITY:AUTO -->| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 9 PASS / 63 (14.3%) · 0/19 ported match · INFORMATIVE 0/19 · 0 placeholder-only gates are not evidence · 35/44 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge unknown)

_Generated 2026-12-14T10:18:20Z from live scanner + watercup oracle — do not edit by hand._<!-- /PARITY:AUTO -->

# Checkpoint 71 — CP71/v98: AG10 allowlist_entry_for + script_is_executable ported

## Changes
- `shell_hooks_allowlist_entry_for()` — loads allowlist JSON, iterates entries,
  returns malloc'd JSON string for matching event+command pair (or NULL)
- `shell_hooks_script_is_executable()` — stat(S_IXUSR) check on command path

## Evidence
- `src/agent/shell_hooks.c:517-563`
- `include/hermes_hooks.h:163-172`

## Impact
- **AG10:** 5/11 -> 7/11 public functions (63%)
- **Build:** Clean, 0 errors. Tests: 4/4 pass
- **Commit:** `17c8dc8e6`
