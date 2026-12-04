"""twin for agent/insights.py:_compute_tool_breakdown (method receiver built here)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/insights.py"
    PY_FN = "_compute_tool_breakdown"
    C_FN = "ins_compute_tool_breakdown"

    def call(self, inp, inputs, idx=0):
        engine = self._mod.InsightsEngine(None)
        rows = json.loads(inp) if isinstance(inp, str) else (inp or [])
        return engine._compute_tool_breakdown(rows)

    def norm(self, c, result):
        c.valstr(json.dumps(result, separators=(",", ":"), ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
