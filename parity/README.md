# parity/ — the map between Hermes (Python) and Slermes (C)

This directory answers one question fast: **for this Python module, where is the
C code, and is there a gate that proves it agrees?**

Everything here is generated. Regenerate with:

    python tools/parity_map.py            # manifest.json + MODULE_MAP.md
    python tools/parity_map.py --check    # exit 1 if a module is misfiled

## The files

| file | what it is |
|---|---|
| `manifest.json` | one row per Python module: mirrored C path, annotated home, status, gates, verdicts |
| `MODULE_MAP.md` | the same for reading, with the misfiled worklist |
| `README.md` | this: the naming and folder contract |

## The naming contract

1. **A module's home is its mirrored path.** `hermes_cli/backup.py` lives at
   `src/hermes_cli/backup.c`. A function ported from that module belongs in that
   file, in that directory. No exceptions worth making.
2. **The PoP comment is the link.** `/* PoP: <c_name> @ hermes_cli/backup.py:<fn> */`
   directly above the C definition. The map is built by reading these, so a port
   without one is invisible to every audit in this repo.
3. **One module, one file.** If a port needs helpers, they live in the same file
   or in `<module>_internal.h` beside it — not in another module's file.
4. **Suffixes mean something or they do not exist.** `_gaps`, `_ports`, `_flow`,
   `_flow2`, `_helpers`, `_impl` are not categories; they were places code landed
   when it had no home. The convention is the mirrored path, so those suffixes
   are on the way out (91 files renamed in the first pass).

## The three labels, and the one that means anything

| label | meaning | counts as parity? |
|---|---|---|
| **mirrored** | the C file sits at the mirrored path | no |
| **annotated** | a PoP comment claims the function | **no** — a stub can carry one |
| **verified** | a watercup gate returned MATCH with varying cups | **yes** |

A rising `annotated` count is not progress. Only `verified` is progress, and the
manifest keeps `verified` empty until a gate actually says MATCH. This is the rule
the whole harness exists to enforce; do not let a new report quietly break it.

## Status values in the manifest

- `MIRRORED` — annotated home == mirrored path. Nothing to do.
- `MISFILED` — ported, but the C file has a different name or directory. The
  worklist in `MODULE_MAP.md`; each one is a rename, not a rewrite.
- `EMPTY_MIRROR` — a C file exists at the mirrored path and claims no PoP. Either
  an empty stub or a file whose ports are annotated elsewhere.
- `NO_POP` — nothing anywhere in `src/` claims this module.

## Why the first pass was 91 renames, not 318

Of the 318 misfiled modules, 91 were the only module claimed by their file and
had no other module pointing at the same target, so the rename is unambiguous:
move the file to the mirrored path, regenerate `build/objects.mk`, build. The
remaining 227 share files (`cli_gaps.c`, `web_server.c`, `run.c`) and need the
code split before they can be named — that is a port task, not a rename.
