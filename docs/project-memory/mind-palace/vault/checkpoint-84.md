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

# Checkpoint 84 — Battleship 

## Implementation: Edit diff path helpers

### Ported Functions
1. **`display_resolved_path()`** — `src/cli/display_core.c:2010-2062`
   Port of Python `_resolved_path()`. Resolves ~ expansion, prepends cwd for relative paths,
   calls realpath() for canonicalization. Falls back gracefully when file doesn't exist.

2. **`display_snapshot_text()`** — `src/cli/display_core.c:2066-2082`
   Port of Python `_snapshot_text()`. Reads file content in binary mode, returns malloc'd string.
   Caps at 1MB to avoid OOM. Returns NULL on any error.

3. **`display_diff_path()`** — `src/cli/display_core.c:2086-2098`
   Port of Python `_display_diff_path()`. Strips cwd prefix to show relative paths in diffs.

### Declared in `include/hermes_display.h:289-302`

### Build: clean, 0 errors, 0 warnings. Tests: 4/4 pass.
