"""twin for agent/kanban_stop.py:_tool_call_name (dict arm)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/kanban_stop.py"
    PY_FN = "_tool_call_name"
    C_FN = "ks_tool_call_name"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.kanban_stop")
        return mod._tool_call_name(fx.get("tc"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
