"""Twin for tools/fuzzy_match.py:_strategy_trimmed_boundary.

Input is "<pattern>|||<content>" (the harness format). The reference returns a list of Span tuples, and the
C port emits the same list as comma-joined "start:end" -- the previous auto-generated twin assumed a single
size_t 'nmatch' and raised TypeError: int() argument ... not 'list' on EVERY input, which the runner reports
as GATE DEFECT: the LIVE function raised on all inputs.
"""
import os
import sys

from watercup_twin_runtime import TwinBase

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
_NS = None


def _load():
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    from tools import fuzzy_match as m
    return m


def _fmt(spans):
    out = []
    for s in spans or []:
        st, en = (s.start, s.end) if hasattr(s, "start") else (s[0], s[1])
        out.append("%d:%d" % (int(st), int(en)))
    return ",".join(out)


class _Twin(TwinBase):
    PY_MODULE = "tools/fuzzy_match.py"
    PY_FN = "_strategy_trimmed_boundary"
    C_FN = "fuzzy_match_strategy_trimmed_boundary"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        raw = inputs[idx]
        pattern, _, content = raw.partition("|||")
        return _fmt(_NS._strategy_trimmed_boundary(content, pattern))


_t = _Twin()
trace = _t.trace
run = _t.run
