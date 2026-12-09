"""twin for agent/models_dev.py:ModelInfo.has_cost_data."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "ModelInfo.has_cost_data"
    C_FN = "models_dev_has_cost_data"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.models_dev")
        e = fx.get("entry") or {}
        o = mod.ModelInfo.__new__(mod.ModelInfo)
        sa = object.__setattr__
        sa(o, "cost_input", (e.get("cost") or {}).get("input") or 0)
        sa(o, "cost_output", (e.get("cost") or {}).get("output") or 0)
        return "true" if o.has_cost_data() else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
