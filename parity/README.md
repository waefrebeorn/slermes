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

## Why the naming pass stopped at 91 renames

Every remaining candidate was measured before it was moved: how much of the file
is actually the target module? (annotated functions / all top-level functions)

    dominance 0.88   src/agent/file_safety_ports.c   -> agent/file_safety.py
    dominance 0.75   src/gateway/pairing_helpers.c   -> gateway/pairing.py
    dominance 0.60   src/agent/anthropic_adapter_flow2.c -> agent/anthropic_adapter.py
    dominance 0.14   src/gateway/gw_session.c        -> gateway/session_transcript.py

**Zero of 41 candidates reach 0.9.** A file that is 60% module A, 25% module B and
15% un-annotated helpers cannot be renamed to A's path without lying about what it
contains, and moving it would leave B's ports in a file named after A.

Two attempts made this concrete, both reverted:

  - merging `tools/flux3_video_tool.c` into
    `agent/chat_completion_stream_monitor.c` because the former carries one
    annotation for the latter. flux3_video_tool.c is its own module's canonical
    file -- the merge would have buried a whole tool in a 13-line constants file.
  - renaming `src/hermes_cli/main.c` to `backend_identity.c` because main.c carries
    one annotation for that module. The file is the CLI entry point.

The rule that survives: **rename only a file that is not itself a module's
canonical file, whose only claimed module is the target, and whose content is
dominated by it.** That is what the 91 satisfied and what the rest fail.

The remaining work is not naming. `SPLIT` (1,044 modules) means the ports are
spread across several files: closing it means moving functions into the canonical
file, carrying their static helpers, and re-gating -- a port task, one function at
a time, with a watercup verdict on each.

## The first pass (kept for the record)

Of the 318 modules flagged misfiled in the first scan, 91 were the only module
claimed by their file and had no other module pointing at the same target, so the
rename was unambiguous: move the file to the mirrored path, regenerate
`build/objects.mk`, build. Those 91 stand -- verified after the fact that none of
them moved a file which was itself some module's canonical home.
