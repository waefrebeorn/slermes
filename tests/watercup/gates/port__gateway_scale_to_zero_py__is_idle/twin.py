'''twin for gateway/scale_to_zero.py:is_idle.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/scale_to_zero.py"
    PY_FN = "is_idle"
    C_FN = "stz_is_idle_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.scale_to_zero")
        return "true" if mod.is_idle(active_work_count=fx.get("active_work_count") or 0, seconds_since_last_inbound=fx.get("seconds_since_last_inbound") or 0.0, idle_timeout_seconds=fx.get("idle_timeout_seconds") or 0.0, has_live_background_work=bool(fx.get("has_live_background_work"))) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
