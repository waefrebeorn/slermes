"""twin for gateway/platforms/base.py:_is_animation_url."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_is_animation_url"
    C_FN = "gw_base__is_animation_url"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.base")
        fn = None
        for name in dir(mod):
            o = getattr(mod, name)
            if isinstance(o, type) and hasattr(o, "_is_animation_url"):
                fn = o._is_animation_url
                break
        return "true" if fn(fx.get("value") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
