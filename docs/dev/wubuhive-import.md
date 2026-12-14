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

# The hive memory substrate, imported

`lib/wubuhive/` is a verbatim copy of [WuBuHIVE](https://github.com/waefrebeorn/WuBuHIVE) — the ~WuBu~ hive memory
substrate, extracted from this engine and now maintained upstream. Pinned at commit `5987eac573c8`
(2026-12-01, "OOM shim gains persistent failure; the map gate proves its retry budget").

## What is in it

| module | what it gives you |
|---|---|
| `wb_hive` | linked fixed blocks + skipfield + freelist; elements stored **inline**, address stable until drop, O(1) erase |
| `wb_tagheap` | tagged-lifetime heaps over hive memory, one per thread |
| `wb_pool` | worker pool whose job queue is hive memory; per-thread heaps die with their threads |
| `wb_budget` | named byte budgets that fail the build when exceeded |
| `wb_frame` | bump allocator reset once per frame |
| `wb_tls` | one pointer per thread, portably |
| `wb_atomic` | the small atomic subset used above |

C11, no dependencies, no global state. Verified here, not quoted:

```
make -C lib/wubuhive test        # 23620 checks, 0 failed
```

That is upstream's own suite, running from the vendored bytes, built with the vendored `src/` — the same number the
project README claims, produced on this machine.

## Why it is vendored rather than referenced

The repo's `docs/CONSUMERS.md` records the alternative: a copy in another tree drifted **194 lines** behind canonical
with every test green, because nothing compared the two. A submodule or a build-time fetch would be structurally
better, but both change how the tree builds for anyone who clones it. So: verbatim copy + a gate that fails on drift.

## The gate

```
make check-hive-vendored                       # vendored bytes == UPSTREAM.json
python tests/check_hive_vendored.py --online   # ... and == upstream at the pinned commit, and is the pin the tip?
python tests/check_hive_vendored.py --refresh  # re-pin from a clone (WUBU_HIVE_SRC, default ~/WuBuHIVE)
```

- `LOCAL_DRIFT` — a vendored file was edited in place. The edit is real but invisible upstream, so the next import
  deletes it. Re-import instead of patching here.
- `UPSTREAM_NEW` — the pin is no longer `main`. Not a failure of this tree; a work item with a compare link.
- Exit code is 1 on drift, so it can be a pre-push gate.

`--refresh` reads `.git/HEAD` directly instead of shelling out to `git`: the `git` on PATH on this box is the
WindowsApps shim and dies with "Access is denied", and a gate that needs a working git to check a vendored copy is a
gate that reports "unknown" on the machine that needs it most.

## Relationship to `lib/libhive`

They are **different designs**, not the same module at different ages:

| | `lib/libhive/hive.[ch]` (this tree) | `lib/wubuhive` → `wb_hive` (canonical) |
|---|---|---|
| slot contents | `void *ptr` — a hive of references | elements stored inline, `elem_size` at init |
| handle | `hive_handle_t` from `hive_insert` | `wb_hive_emit` returns the element address; optional validated handles |
| growth | fixed block cap | `wb_hive_init_growing`, `max_block_cap` |
| teardown | `hive_clear` | `wb_hive_clear_with(dtor)` |
| validation | none | `wb_hive_validate` (0 = consistent) |

17 files under `src/` use the pointer hive. Rewriting them onto `wb_hive` is a design change per call site (the
element becomes inline, so `void*` payloads move into the element), not a rename — it is queued as consumer work, not
done by this import. The canonical module is available to new code today: `#include "wb_hive.h"` resolves via
`-Ilib/wubuhive/include` (build/libs-config.mk).

## Linked, not merely vendored

For one batch this import was decoration. `CFLAGS += -Ilib/wubuhive/include` makes `#include "wb_hive.h"` resolve, and
`tests/check_hive_vendored.py` proves the bytes are upstream's -- but nothing compiled `lib/wubuhive/src/*.c`, so no
product binary contained a single `wb_` symbol. A header on an include path with no translation unit behind it links
cleanly right up to the first call site, which is the worst time to find out.

Now:

- `WUBUHIVE_OBJ` (six objects: `wb_budget`, `wb_frame`, `wb_hive`, `wb_pool`, `wb_tagheap`, `wb_tls`) is part of
  `LIB_OBJ` (build/libs-config.mk), so **every** product target carries the substrate and ABI drift surfaces as a link
  error rather than as a surprise at a consumer.
- `make check-hive-link` compiles `tests/hive_link_probe.c` against those exact objects with the product's own CFLAGS
  and runs it: **32 checks, 0 failed**. It exercises emit/drop/reuse, `wb_hive_validate`, handle staleness
  (`handle_get` must reject a dropped handle), growth that preserves the first element's address across 200 emits, and
  the pool and budget faces.
- Measured on the product binary: `nm slermes.exe | grep -c " T wb_"` -> **56** symbols, including `wb_hive_emit` and
  `wb_pool_new`; `./slermes.exe --version` still exits 0.

Three gates now cover three different lies:

    make check-hive-vendored   the bytes are upstream's        (content)
    make -C lib/wubuhive test  upstream's suite still passes   (behaviour, out of tree)
    make check-hive-link       THIS product can call it        (link + call, in tree)

`wb_atomic.h` has no `.c`: it is header-only, which is why the object list has six entries for seven headers.
