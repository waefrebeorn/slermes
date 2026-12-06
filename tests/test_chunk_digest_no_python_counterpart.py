#!/usr/bin/env python3
"""Guard: the chunk-digest subsystem has NO Python counterpart, so it must not be gate-claimed as PORTED.

Two C symbols were bound to Python names that do not exist:
  * cc_build_chunk_digests      -> ContextCompressor._build_chunk_digests      (absent)
  * cc_serialize_turns_for_digest -> (no annotation at all; a C-only helper)

A whole-tree search for `chunk_digest` and `_LEAN_DIGEST` returns nothing in the Python distribution, so
this is C-only code. A gate reporting PORTED for it is reporting a phantom binding -- the same defect class
as cc_strip_image_parts_from_parts, which was bound to a non-existent _strip_image_parts_from_parts.

This test passes while the names are absent and FAILS if Python ever grows them, which is the signal to
re-verify the port for real (and to remove the RELABELLED notes) rather than leave a stale claim.

Usage: python tests/test_chunk_digest_no_python_counterpart.py
"""
from __future__ import annotations

import glob
import os
import sys

WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

C_ONLY_NAMES = ("chunk_digest", "_LEAN_DIGEST", "_serialize_turns_for_digest")


def main() -> int:
    if not os.path.isdir(WS):
        print(f"python tree not found: {WS}", file=sys.stderr)
        return 2
    hits: dict[str, list[str]] = {}
    for path in glob.glob(WS + r"\**\*.py", recursive=True):
        try:
            text = open(path, encoding="utf-8", errors="ignore").read()
        except OSError:
            continue
        for name in C_ONLY_NAMES:
            if name in text:
                hits.setdefault(name, []).append(path.replace(WS, ""))
    if hits:
        print("FAIL: Python now contains names this port was documented as having no counterpart for.")
        for name, files in sorted(hits.items()):
            print(f"  {name}: {len(files)} file(s), e.g. {files[0]}")
        print("  -> re-verify cc_build_chunk_digests / cc_serialize_turns_for_digest against the real Python")
        print("     implementation, then remove the RELABELLED / C-ONLY notes in the C sources.")
        return 1
    print(f"chunk-digest guard: none of {len(C_ONLY_NAMES)} names appear in the Python tree "
          f"({len(glob.glob(WS + r'\\**\\*.py', recursive=True))} files scanned) -- the C-only notes stand")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
