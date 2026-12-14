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

# Goal & Mantra — mind palace

## Mantra
"Rewriting from scratch in C is the point. Every function must have real
logic. No façades. No stubs. No placeholders."

## Core Directive
Close REAL_GAPs across the whole ecosystem — agent, tools, platforms,
plugins, and every third-party dependency. Nothing is N/A; nothing is "not
doable". Every watercup MISMATCH that flips to MATCH is a win; every oracle
that goes green with real cases behind it is a win.

## System (the detectors, not hand-typed numbers)
- Live scanner → `live_parity_scan.json` → walkway sentinels (`make parity`)
- Diff oracle → C vs LIVE Python outputs
- Watercup → trace-cup path parity (22,603 gates)
- Bootleg hunter → echo/no-work stubs
- Reality audit → body-level honest scoreboard

## Next Mission
1. Close pure-function REAL_GAPs (oracle + watercup proof per bite).
2. Expand watercup coverage; fix ported-gate harness signatures.
3. SLERM the third-party dependency front.
4. Sync upstream when behind; port the delta.
