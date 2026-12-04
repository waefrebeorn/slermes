"""twin for agent/insights.py:_compute_activity_patterns (method receiver built here).

The shared walker would pass the fixture text as `self`; the method only reads
its argument, so InsightsEngine(None) is the receiver and the parsed session list
is the real argument. Compact JSON on both sides.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/insights.py"
    PY_FN = "_compute_activity_patterns"
    C_FN = "ins_compute_activity_patterns"

    def call(self, inp, inputs, idx=0):
        engine = self._mod.InsightsEngine(None)
        sessions = json.loads(inp) if isinstance(inp, str) else (inp or [])
        return engine._compute_activity_patterns(sessions)

    def norm(self, c, result):
        c.valstr(json.dumps(result, separators=(",", ":"), ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
