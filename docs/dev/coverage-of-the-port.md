<!-- PARITY:AUTO -->
| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 5,928 PASS / 8,909 (66.5%) · 1239/2354 ported match · INFORMATIVE 1234/1563 · 791 placeholder-only gates are not evidence · 971/5187 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-14T09:49:22Z from live scanner + watercup oracle — do not edit by hand._
<!-- /PARITY:AUTO -->

# How much of the port has a gate at all

The watercup sweep reports on areas, and every area it can report on is green. This measures the other direction: how much
of the ported source is in an area at all.

## Method

- Port files: every `.c` under `src/` and `lib/` containing a `/* PoP: <symbol> @ ... */` marker.
- A file counts as harnessed when some `tests/t_port_*.c` includes it by name (`#include "x.c"`).

## Result

| | count |
|---|---|
| port files with PoP markers | 2,227 |
| PoP-marked functions | 27,849 |
| files with a harness | 531 |
| functions in harnessed files | 9,436 |
| **files without a harness** | **1,696** |
| **functions in them** | **18,413 (66%)** |

The 2,504 green areas cover 531 files. Two thirds of the ported functions are in the 1,696 files no area touches.

## Caveats, because the number cuts both ways

- Detection is by `#include` in a harness. Object-linked areas (harness links `.o` files instead of including the source)
  are not detected, so some of the 1,696 are covered by a harness this scan cannot see. `cov_area.py` documents the same
  limit from the other side.
- A function in an ungated file can still be exercised indirectly by a harness that tests a caller.
- A PoP marker is a claim, not a fact: 657 of them are dead code (`docs/dev/dead-port-functions.md`).

So 66% is an upper bound on ungated, and 34% is an upper bound on gated.

## What this means for the green sweep

Green means the areas that exist agree with Python. It says nothing about the 1,696 files that have no area, and a rising
green count cannot say anything about them. The honest summary of the port is two numbers, not one:

    gates:    2,503 of 2,504 areas verified
    coverage: 9,436 of 27,849 ported functions in a harnessed file (34%)

Priority for new areas is not alphabetical and not by file size: an ungated file the product actually calls is a live bug
surface; an ungated file with dead functions is neither.
