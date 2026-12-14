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

# Objects deliberately kept out of the link

All 903 formerly-orphaned translation units were added to `build/objects.mk` in one move
(`CUPBOARD_ORPHANS`) and the breakage was fixed afterwards, rather than the list being grown
one object at a time until a link happened to pass. That surfacing pass found **26 files with
122 compile errors**; 23 were fixed and 3 are listed here because fixing them is a rewrite,
not a repair.

| object | why it stays out | what fixing it requires |
|---|---|---|
| `src/agent/port_turn_summary.o` | implements `turn_tally_total_tools()` and friends against an older tally layout (`counts[]` beside `nouns[]`), while `include/port_turn_summary.h` and the already-linked `src/agent/turn_summary.c` own that API | rewriting the .c onto the header's `noun_entry_t` model, then deleting the duplicate implementation |
| `src/tools/computer_use.o` | `make_windows_backend()` assigns `void *state` functions to `cu_backend_t` slots declared `(void)` in `include/hermes_computer_use.h` — an older backend ABI | converting the 12 `win_*` implementations to the header's signatures (and their call sites) |
| `src/skills_hub_catalog.o` | dereferences `hive_t`, which `lib/libhive/hive.h` deliberately keeps opaque; it wants an older, concrete hive struct | rewriting against `hive_count()/hive_get()` accessors |

Everything else from the 903 is in the product.
