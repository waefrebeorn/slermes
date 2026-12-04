"""twin for agent/insights.py:format_terminal (method receiver built here)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/insights.py"
    PY_FN = "format_terminal"
    C_FN = "ins_format_terminal"

    def call(self, inp, inputs, idx=0):
        engine = self._mod.InsightsEngine(None)
        report = json.loads(inp) if isinstance(inp, str) else (inp or {})
        return engine.format_terminal(report)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
