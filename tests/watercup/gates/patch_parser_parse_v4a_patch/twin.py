"""Twin for tools/patch_parser.py:parse_v4a_patch.

Mirrors the harness walk exactly so the cup shape is comparable: V start_idx /
V end_idx, then per input line a loop tick plus the op/content value cups in the
harness's order (U|/A|/D|/M| markers, the @@ hint, and each content line with
its prefix), the validation loop ticks, and the final summary. The final summary
and the validation tick count come from the LIVE function, so a C parse that
diverges semantically cannot hide behind the traced copy.

Marker helpers mirror the C harness's strstr-based matcher (not Python's
column-0 regex); the agreed fixture subset keeps the two in agreement.
"""
import os
import sys

from watercup_twin_runtime import TwinBase
from watercup_py import Cup

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
_NS = None


def _load():
    global _NS
    if _NS is None:
        if QUARRY not in sys.path:
            sys.path.insert(0, QUARRY)
        from tools import patch_parser as m
        _NS = m
    return _NS


def _c_trim(s):
    i = 0
    while i < len(s) and s[i] in " \t":
        i += 1
    j = len(s)
    while j > i and s[j - 1] in " \t\r\n":
        j -= 1
    return s[i:j]


def _match_file_marker(line, opkw):
    if not line.startswith("***"):
        return None
    p = line[3:].lstrip(" ")
    if not p.startswith(opkw):
        return None
    p = p[len(opkw):].lstrip(" ")
    if not p.startswith("File:"):
        return None
    return _c_trim(p[5:].lstrip(" "))


def _match_move_marker(line):
    if not line.startswith("***"):
        return None
    p = line[3:].lstrip(" ")
    if not p.startswith("Move"):
        return None
    p = p[4:].lstrip(" ")
    if not p.startswith("File:"):
        return None
    p = p[5:].lstrip(" ")
    arrow = p.find("->")
    if arrow == -1:
        return None
    src = p[:arrow].rstrip(" \t")
    dst = _c_trim(p[arrow + 2:])
    return src, dst


def _lines(inp):
    return [ln[:-1] if ln.endswith("\r") else ln for ln in inp.split("\n")]


class _Twin(TwinBase):
    PY_MODULE = "tools/patch_parser.py"
    PY_FN = "parse_v4a_patch"
    # Must equal the harness's WCUP_BEGIN label ("parse_v4a_patch") — the cup
    # folds the function name, so a mismatch here fails every input.
    C_FN = "parse_v4a_patch"

    def call(self, inp, inputs, idx=0):
        return _load().parse_v4a_patch(inp)

    def trace(self, inp, inputs, idx=0):
        c = Cup(self.C_FN)
        lines = _lines(inp)

        # C: start_idx = -2, end_idx = nlines; last Begin before the End wins.
        start_idx = -2
        end_idx = len(lines)
        for i, line in enumerate(lines):
            if "*** Begin Patch" in line or "***Begin Patch" in line:
                start_idx = i
            elif "*** End Patch" in line or "***End Patch" in line:
                end_idx = i
                break
        if start_idx == -2:
            start_idx = -1
        c.valstr(str(start_idx))
        c.valstr(str(end_idx))

        # Transcribed C parse (structure cups only).
        ops = []
        cur = -1
        cur_hunk_nlines = 0

        def new_op(path, new_path, typ):
            nonlocal cur, cur_hunk_nlines
            if cur >= 0 and cur_hunk_nlines > 0:
                ops[cur]["n_hunks"] += 1
                cur_hunk_nlines = 0
            ops.append({"path": path, "new_path": new_path, "type": typ, "n_hunks": 0})
            cur = len(ops) - 1
            cur_hunk_nlines = 0

        for i in range(start_idx + 1, end_idx):
            c.loop()
            line = lines[i]
            upd = _match_file_marker(line, "Update")
            add = _match_file_marker(line, "Add")
            dele = _match_file_marker(line, "Delete")
            move = _match_move_marker(line)
            if upd:
                new_op(upd, "", 1)
                c.valstr("U|" + upd)
            elif add:
                new_op(add, "", 0)
                c.valstr("A|" + add)
            elif dele:
                new_op(dele, "", 2)
                c.valstr("D|" + dele)
            elif move:
                new_op(move[0], move[1], 3)
                c.valstr("M|" + move[0] + "|" + move[1])
            elif line.startswith("@@"):
                if cur >= 0 and cur_hunk_nlines > 0:
                    ops[cur]["n_hunks"] += 1
                    cur_hunk_nlines = 0
                cur_hunk_nlines = 0
                a = line[2:].lstrip(" ")
                b = a.find("@@")
                hint = ""
                if b != -1:
                    hint = a[:b].rstrip(" \t")
                c.valstr(hint)
            elif cur >= 0 and line != "":
                if line[0] == "+":
                    c.valstr("+" + line[1:])
                    cur_hunk_nlines += 1
                elif line[0] == "-":
                    c.valstr("-" + line[1:])
                    cur_hunk_nlines += 1
                elif line[0] == " ":
                    c.valstr(" " + line[1:])
                    cur_hunk_nlines += 1
                elif line[0] == "\\":
                    pass
                else:
                    c.valstr(" " + line)
                    cur_hunk_nlines += 1

        if cur >= 0 and cur_hunk_nlines > 0:
            ops[cur]["n_hunks"] += 1

        # Live result supplies the final summary and the validation tick count,
        # so the C side is compared against the real function, not the mirror.
        live_ops, live_err = _load().parse_v4a_patch(inp)
        if len(live_ops) == 0:
            c.valstr("EMPTY")
            return c.finalize()

        for _ in live_ops:
            c.loop()
        if live_err:
            c.valstr("Parse error: " + live_err)
        else:
            c.valstr(str(len(live_ops)))
        return c.finalize()


_t = _Twin()
trace = _t.trace
run = _t.run