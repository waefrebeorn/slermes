"""twin for agent/insights.py:_compute_platform_breakdown (method, receiver built here).

The shared walker would hand the live METHOD the raw fixture text as its first
positional argument, i.e. as `self`, so every input answered the same thing. The
method only reads `self` never, so an engine built with db=None is enough, and
the fixture (a JSON array of session rows) is the real argument. The port emits
compact JSON, so norm dumps the live list of dicts with the same separators;
dict order is insertion order on both sides.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/insights.py"
    PY_FN = "_compute_platform_breakdown"
    C_FN = "ins_compute_platform_breakdown"

    def call(self, inp, inputs, idx=0):
        engine = self._mod.InsightsEngine(None)
        sessions = json.loads(inp) if isinstance(inp, str) else (inp or [])
        return engine._compute_platform_breakdown(sessions)

    def norm(self, c, result):
        c.valstr(json.dumps(result, separators=(",", ":"), ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
