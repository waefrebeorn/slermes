"""twin for agent/model_metadata.py:get_next_probe_tier."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "get_next_probe_tier"
    C_FN = "mm_get_next_probe_tier"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.model_metadata")
        r = mod.get_next_probe_tier(fx.get("current_length") or 0)
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
