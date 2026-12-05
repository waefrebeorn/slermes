"""Twin for tools/fuzzy_match.py:_strategy_block_anchor.

Cup = walk + value. The walk is reproduced branch-for-branch from the harness: branch(plines < 2); when
plines>=2 the first/last pattern lines are compared against the window's first/last content lines with
whitespace stripped (branch per window, a second branch only when the first line hits, ncand++ on both);
branch(ncand == 1); then per candidate branch(plines <= 2) and branch(matches != NULL) -- which the harness
reads off the C pointer, so the equivalent here is bool(spans) from the same call.

Fixture format: "<pattern>\t<content>" with literal \n / \t escape pairs decoded exactly like the harness.
"""
import os
import sys

from watercup_twin_runtime import TwinBase
from watercup_py import Cup

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
_NS = None


def _load():
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    from tools import fuzzy_match as m
    return m


def _decode(s):
    out = []
    i = 0
    while i < len(s):
        if s[i] == "\\" and i + 1 < len(s) and s[i + 1] in "nt":
            out.append("\n" if s[i + 1] == "n" else "\t")
            i += 2
        else:
            out.append(s[i])
            i += 1
    return "".join(out)


def _strip(s):
    return s.strip(" \t")


def _fmt(spans):
    if not spans:
        return "[]"
    return ";".join("%d-%d" % (int(s[0]), int(s[1])) for s in spans)


class _Twin(TwinBase):
    PY_MODULE = "tools/fuzzy_match.py"
    PY_FN = "_strategy_block_anchor"
    C_FN = "fuzzy_match_strategy_block_anchor"

    def _fields(self, idx, inputs):
        raw = _decode(inputs[idx])
        pattern, _, content = raw.partition("\t")
        return pattern, content

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        pattern, content = self._fields(idx, inputs)
        return _fmt(_NS._strategy_block_anchor(content, pattern))

    def trace(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        pattern, content = self._fields(idx, inputs)
        c = Cup(getattr(self, "_cup_label", self.C_FN))
        pl = pattern.split("\n")
        plines = len(pl)
        c.branch(plines < 2)
        if plines >= 2:
            first = _strip(pl[0])
            last = _strip(pattern.split("\n", 1)[1])
            clines = content.split("\n")
            ncand = 0
            if len(clines) >= plines:
                for i in range(0, len(clines) - plines + 1):
                    if _strip(clines[i]) == first:
                        c.branch(True)
                        if _strip(clines[i + plines - 1]) == last:
                            c.branch(True)
                            ncand += 1
                        else:
                            c.branch(False)
                    else:
                        c.branch(False)
            c.branch(ncand == 1)
            spans = _NS._strategy_block_anchor(content, pattern)
            for _ in range(ncand):
                c.branch(plines <= 2)
                c.branch(bool(spans))
        spans = _NS._strategy_block_anchor(content, pattern)
        c.valstr(_fmt(spans))
        return c.finalize()


_t = _Twin()
trace = _t.trace
run = _t.run
