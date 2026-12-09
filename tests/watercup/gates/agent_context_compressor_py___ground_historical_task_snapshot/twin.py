"""twin for agent/context_compressor.py:_ground_historical_task_snapshot."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_ground_historical_task_snapshot"
    C_FN = "cc_ground_historical_task_snapshot"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = getattr(mod, "_ground_historical_task_snapshot", None) or getattr(mod.ContextCompressor, "_ground_historical_task_snapshot")
        return fn(fx.get("summary") or "", fx.get("messages") or [])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
