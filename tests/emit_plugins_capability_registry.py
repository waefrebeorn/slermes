#!/usr/bin/env python3
"""emit_plugins_capability_registry.py -- regenerate w26_pluginscmd_1f9092's capability table from the LIVE module.

The area's C port (src/hermes_cli/plugins_cmd_capabilities.c) carries `PC_CAPS`, a copy of
`hermes_cli/plugin_capabilities.py::_CAPABILITY_ROWS`, plus the row count in its public header. Nothing generated them,
so every upstream edit to the registry (a capability added, removed, re-worded, or a legacy gate re-pathed) left the C
copy one revision behind and the area red on its single `constants` case.

This regenerates both from the reference itself:

    python tests/emit_plugins_capability_registry.py           # rewrite
    python tests/emit_plugins_capability_registry.py --check   # exit 1 if stale

The table is emitted in declaration order (the consent screen and the oracle both compare row for row), the legacy gate
path is encoded as the C field's comma-joined form (`("llm", "allow_x")` -> `"llm,allow_x"`, `()` -> `""`), and
descriptions are word-wrapped into adjacent C string literals at ~100 columns.

After a rewrite the fixture is stale by construction: bake the area (harness vs LIVE reference) and only when the ORACLE
line reads 0 mismatches re-record. The emitter never touches the fixture.
"""
from __future__ import annotations

import argparse
import importlib.util
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
QUARRY = os.path.join(os.path.dirname(REPO), "hermes-agent")

AREA = "w26_pluginscmd_1f9092"
DOTTED = "hermes_cli.plugin_capabilities"
REL = "hermes_cli/plugin_capabilities.py"
C_TARGET = "src/hermes_cli/plugins_cmd_capabilities.c"
H_TARGET = "include/noc_w26_pluginscmd_1f9092.h"

BEGIN = "/* BEGIN GENERATED: _CAPABILITY_ROWS -- tests/emit_plugins_capability_registry.py */"
END = "/* END GENERATED */"

# count macro in the public header: one line, the array bound in the .c.
COUNT_RE = re.compile(r"^#define W26_PLUGINSCMD_1F9092_CAPABILITY_COUNT \d+$", re.M)

DESC_INDENT = 5          # `     "..."` -- continuation lines sit under the first element
WRAP_WIDTH = 100         # docs/dev/c-standards.md: keep lines to ~100 columns


def load_live():
    """Load the quarry's plugin_capabilities module by path (no package __init__ side effects)."""
    parts = DOTTED.split(".")
    for i in range(1, len(parts)):
        pname = ".".join(parts[:i])
        if pname in sys.modules:
            continue
        pdir = os.path.join(QUARRY, *parts[:i])
        spec = importlib.util.spec_from_file_location(
            pname, os.path.join(pdir, "__init__.py"), submodule_search_locations=[pdir])
        mod = importlib.util.module_from_spec(spec)
        sys.modules[pname] = mod
        try:
            spec.loader.exec_module(mod)
        except Exception:  # noqa: BLE001 -- the parent package is only a namespace here
            pass
    src = os.path.join(QUARRY, REL)
    spec = importlib.util.spec_from_file_location(DOTTED, src)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[DOTTED] = mod
    spec.loader.exec_module(mod)
    return mod


def rows() -> list[tuple[str, tuple[str, ...], str]]:
    return [(cid, tuple(path), desc) for cid, path, desc in load_live()._CAPABILITY_ROWS]


def c_string(s: str) -> str:
    out = []
    for ch in s:
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\t":
            out.append("\\t")
        elif ord(ch) < 32:
            out.append("\\x%02x" % ord(ch))
        else:
            out.append(ch)
    return '"' + "".join(out) + '"'


def wrap_desc(desc: str) -> list[str]:
    """Word-wrap *desc* into chunks that each fit one C literal line; spaces stay at chunk ends."""
    width = WRAP_WIDTH - DESC_INDENT - 2
    words = desc.split(" ")
    chunks: list[str] = []
    cur = ""
    for word in words:
        piece = word + " "
        if cur and len(cur) + len(piece) > width:
            chunks.append(cur)
            cur = piece
        else:
            cur += piece
    if cur:
        chunks.append(cur)
    if chunks and chunks[-1].endswith(" "):    # the description ends at its last word
        chunks[-1] = chunks[-1][:-1]
    return chunks or [""]


def render(rs: list[tuple[str, tuple[str, ...], str]]) -> str:
    lines = [BEGIN,
             "static const pc_capability PC_CAPS[W26_PLUGINSCMD_1F9092_CAPABILITY_COUNT] = {"]
    for cid, path, desc in rs:
        legacy = ",".join(path)
        if any("," in part for part in path):  # the comma-joined field cannot encode such a component
            raise SystemExit("capability %r: legacy path %r contains a comma" % (cid, path))
        lines.append('    {%s, %s,' % (c_string(cid), c_string(legacy)))
        chunks = wrap_desc(desc)
        for i, chunk in enumerate(chunks):
            last = i == len(chunks) - 1
            lines.append(" " * DESC_INDENT + c_string(chunk) + ("}," if last else ""))
    lines.append("};")
    lines.append(END)
    return "\n".join(lines)


def sync(rs: list[tuple[str, tuple[str, ...], str]]) -> tuple[str, str]:
    c_path = os.path.join(REPO, C_TARGET)
    h_path = os.path.join(REPO, H_TARGET)
    with open(c_path, encoding="utf-8") as fh:
        c_text = fh.read()
    with open(h_path, encoding="utf-8") as fh:
        h_text = fh.read()

    a = c_text.find(BEGIN)
    b = c_text.find(END)
    if a < 0 or b < a:
        raise SystemExit("%s: generated-region markers not found" % C_TARGET)
    c_new = c_text[:a] + render(rs) + c_text[b + len(END):]

    h_new, n = COUNT_RE.subn(
        "#define W26_PLUGINSCMD_1F9092_CAPABILITY_COUNT %d" % len(rs), h_text, count=1)
    if n != 1:
        raise SystemExit("%s: capability-count macro not found" % H_TARGET)
    return c_new, h_new


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    rs = rows()
    c_new, h_new = sync(rs)
    if args.check:
        stale = []
        for rel, new in ((C_TARGET, c_new), (H_TARGET, h_new)):
            with open(os.path.join(REPO, rel), encoding="utf-8") as fh:
                if fh.read() != new:
                    stale.append(rel)
        if stale:
            print("STALE: %s (live registry: %d capabilities)" % (", ".join(stale), len(rs)))
            return 1
        print("OK: %s capability table matches the live reference (%d rows)" % (AREA, len(rs)))
        return 0
    for rel, new in ((C_TARGET, c_new), (H_TARGET, h_new)):
        with open(os.path.join(REPO, rel), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(new)
    print("wrote %s, %s (%d capabilities)" % (C_TARGET, H_TARGET, len(rs)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
