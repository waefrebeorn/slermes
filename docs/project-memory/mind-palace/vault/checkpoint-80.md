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

# Checkpoint 80 — CP80/v107: AG09 display: set/get_tool_preview_max_len ported (4/30, 13%)

## Changes
- `set_tool_preview_max_len(int n)` — sets global max preview length (0=unlimited)
- `get_tool_preview_max_len()` — returns configured max preview length
- Both ported from Python agent/display.py

## Evidence
- `src/cli/display_core.c:1417-1434` — function implementations
- `include/hermes_display.h:250-257` — header declarations

## Impact
- **AG09:** 2/30 → 4/30 (13%) — _trim_error, _detect_tool_failure, set/get_tool_preview_max_len
- **Build:** Clean, 0 errors. Tests: 4/4 pass
