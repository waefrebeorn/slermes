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

# Checkpoint 73 — CP73/v100: AG10 load_allowlist + save_allowlist ported

## Changes
- `shell_hooks_allowlist_load()` — loads allowlist JSON file, returns json_t* or NULL
- `shell_hooks_allowlist_save()` — serializes json_t* to allowlist file

## Evidence
- `src/agent/shell_hooks.c:515-548`
- `include/hermes_hooks.h:168-179`

## Impact
- **AG10:** 8/11 -> 10/11 public functions (91%)
- **Build:** Clean, 0 errors. Tests: 4/4 pass
- **Commit:** `58213e06a`
