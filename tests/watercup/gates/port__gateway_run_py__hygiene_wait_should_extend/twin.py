'''twin for gateway/run.py:hygiene_wait_should_extend.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "hygiene_wait_should_extend"
    C_FN = "grun_hygiene_extend_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.run")
        return "true" if mod.hygiene_wait_should_extend(idle=fx.get("idle") or 0.0, timeout=fx.get("timeout") or 0.0, waited=fx.get("waited") or 0.0, ceiling=fx.get("ceiling") or 0.0, fence_cancelled=bool(fx.get("fence_cancelled"))) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
