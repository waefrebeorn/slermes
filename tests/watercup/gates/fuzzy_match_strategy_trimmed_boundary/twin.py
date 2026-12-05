"""Twin for tools/fuzzy_match.py:_strategy_trimmed_boundary.

The harvest cup is value PLUS TRACE: the harness folds WCUP_BRANCH(np == 0), then per content window a
WCUP_LOOP_TICK(), WCUP_BRANCH(0) for its "multi-line last-trim" probe and WCUP_BRANCH(is_match). A twin that
returns only the span list can never hash equal -- that is why every row mismatched, including the no-match
rows where both sides compute "". So this twin rebuilds the cup exactly as the harness does (Cup.branch /
Cup.loop / Cup.valstr) and then folds the same "start:end" rendering.

Scope note from the harness: single-line patterns only (np==1), where trimming every line equals trimming the
first -- so np is fixed at 1 here too.
"""
import base64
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


def _trim(s):
    return s.strip(" \t")


class _Twin(TwinBase):
    PY_MODULE = "tools/fuzzy_match.py"
    PY_FN = "_strategy_trimmed_boundary"
    C_FN = "fuzzy_match_strategy_trimmed_boundary"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        pattern, _, content = inputs[idx].partition("|||")
        spans = _NS._strategy_trimmed_boundary(content, pattern)
        return ",".join("%d:%d" % (int(s[0]), int(s[1])) for s in (spans or []))

    def trace(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        raw = inputs[idx]
        pattern, _, content = raw.partition("|||")
        c = Cup(getattr(self, "_cup_label", self.C_FN))
        c.branch(False)                     # b0: np == 0 -- the harness pins np to 1
        want = _trim(pattern)
        lines = content.split("\n")
        out = []
        start = 0
        for line in lines:
            c.loop()                        # WCUP_LOOP_TICK()
            c.branch(False)                 # b1: multi-line last-trim, always False at np == 1
            ok = _trim(line) == want
            c.branch(ok)                    # b2
            if ok:
                end = start + len(line)
                if end > len(content):
                    end = len(content)
                out.append("%d:%d" % (start, end))
            start += len(line) + 1
        c.valstr(",".join(out))
        return c.finalize()   # the driver consumes the FINAL hash, not the Cup


_t = _Twin()
trace = _t.trace
run = _t.run
