"""Twin for tools/fuzzy_match.py:_reindent_replacement.

Mirrors the harness walk exactly (B0 empty-new gate, B1 missing first-line gate, the two WCUP_VALSTR sites for
old_first/file_first, the old_indent count value, the B2 equal-indent gate, then per output line a loop tick and the
B3 blank / B3 not-blank and B4 swap / B4 anchor branches) and takes the VALUE from the reference. Fixture is
"region\\x1fold_string\\x1fnew_string".
"""
import os
import sys

from watercup_twin_runtime import TwinBase
from watercup_py import Cup

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
WS = " \t"
_NS = None


def _load():
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    from tools import fuzzy_match as m
    return m


def _first_meaningful(text):
    for line in (text or "").split("\n"):
        if line.strip(WS):
            return line
    return None


def _indent(line):
    n = 0
    while n < len(line) and line[n] in WS:
        n += 1
    return n


class _Twin(TwinBase):
    PY_MODULE = "tools/fuzzy_match.py"
    PY_FN = "_reindent_replacement"
    C_FN = "wc_reindent"

    def _fields(self, idx, inputs):
        parts = inputs[idx].split("\x1f")
        while len(parts) < 3:
            parts.append("")
        return parts[0], parts[1], parts[2]

    def _value(self, region, old_s, new_s):
        return _NS._reindent_replacement(region, old_s, new_s, match_starts_mid_line=False)

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        region, old_s, new_s = self._fields(idx, inputs)
        return self._value(region, old_s, new_s)

    def trace(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        region, old_s, new_s = self._fields(idx, inputs)
        c = Cup(getattr(self, "_cup_label", self.C_FN))
        if not new_s:
            c.branch(True)                       # B0
            c.valstr(self._value(region, old_s, new_s))
            return c.finalize()
        c.branch(False)
        old_first = _first_meaningful(old_s)
        file_first = _first_meaningful(region)
        c.valstr(old_first if old_first else "<none>")
        if not old_first or not file_first:
            c.branch(True)                       # B1
            c.valstr(self._value(region, old_s, new_s))
            return c.finalize()
        c.branch(False)
        c.valstr(file_first)
        old_ind = _indent(old_first)
        file_ind = _indent(file_first)
        c.valstr(str(old_ind))
        if old_ind == file_ind and old_first[:old_ind] == file_first[:old_ind]:
            c.branch(True)                       # B2
            c.valstr(self._value(region, old_s, new_s))
            return c.finalize()
        c.branch(False)
        for line in new_s.split("\n"):
            c.loop()
            if not line.strip(WS):
                c.branch(True)                   # B3 blank
            else:
                li = _indent(line)
                c.branch(False)                  # B3 not blank
                c.branch(li >= old_ind and line[:old_ind] == old_first[:old_ind])   # B4
        c.valstr(self._value(region, old_s, new_s))
        return c.finalize()


_t = _Twin()
trace = _t.trace
run = _t.run
