"""twin for gateway/platforms/base.py:_is_timeout_error."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_is_timeout_error"
    C_FN = "gwb_is_timeout_error"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.base")
        fn = None
        for name in dir(mod):
            o = getattr(mod, name)
            if isinstance(o, type) and hasattr(o, "_is_timeout_error"):
                fn = o._is_timeout_error
                break
        return "true" if fn(fx.get("value")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
