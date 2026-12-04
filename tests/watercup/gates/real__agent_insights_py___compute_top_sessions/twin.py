"""twin for agent/insights.py:_compute_top_sessions (method receiver built here)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/insights.py"
    PY_FN = "_compute_top_sessions"
    C_FN = "ins_compute_top_sessions"

    def call(self, inp, inputs, idx=0):
        engine = self._mod.InsightsEngine(None)
        sessions = json.loads(inp) if isinstance(inp, str) else (inp or [])
        return engine._compute_top_sessions(sessions)

    def norm(self, c, result):
        c.valstr(json.dumps(result, separators=(",", ":"), ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
