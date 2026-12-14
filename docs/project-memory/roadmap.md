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

# Roadmap — Slermes C Translation

The full battle order lives in [ROADMAP.md](../ROADMAP.md); the ranked,
actionable work list is [docs/WORK_DASHBOARD.md](../docs/WORK_DASHBOARD.md).
This file is the .hermes-side summary.

**Rewriting from scratch in C is the point.** Stubs that log + return NULL
are REAL_GAP. There is no N/A and no "not doable" — the whole ecosystem,
including every third-party dependency, is SLERM work.

## Fronts

1. **Close REAL_GAPs** — one module at a time: scanner detail → grep before
   writing → implement/alias → oracle + watercup proof → build → commit.
   Per-area gap order: hermes_cli > agent > gateway > tools > cron. Pick the
   axis that matches the ask (`scripts/parity_coverage.py --dirs|--fanin`).
2. **SLERM third-party dependencies** — whisper.cpp → c11_whisper (active),
   SQLite engine, ncurses (retired by the Lua UI), ctranslate2, and the
   long-horizon crypto/inflate/regex/raster targets. See
   [docs/third-party.md](../docs/third-party.md).
3. **Lua UI substrate** — `src/lv/` (upstream Wua) + `src/lua/slv_ui.c`;
   the ncurses TUI is a dead end on Windows. Lua serves parity; the gap list
   wins when they compete.
4. **Deepen verification** — watercup gates over the pure-function twin
   pool; oracle registry coverage; fail-closed gates everywhere.

## Live per-area numbers

Never hand-typed here. Run:

```bash
python scripts/parity_coverage.py --dirs      # module coverage per area
python tests/slermes_parity_battleground.py --detail   # function gaps
make parity                                   # refresh the sentinel above
```

## Definition of done

REAL_GAP 0, BOOTLEG 0, every port oracle- AND watercup-MATCH, all three
platforms build, every dependency SLERMed or actively being SLERMed. The
phase flips to COMPLETE on its own — no hand-edited victory.
