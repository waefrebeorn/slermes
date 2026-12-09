"""twin for gateway/platforms/whatsapp_common.py:_is_broadcast_chat."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/whatsapp_common.py"
    PY_FN = "_is_broadcast_chat"
    C_FN = "whatsapp_common_is_broadcast_chat"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.whatsapp_common")
        fn = None
        for name in dir(mod):
            o = getattr(mod, name)
            if isinstance(o, type) and hasattr(o, "_is_broadcast_chat"):
                fn = o._is_broadcast_chat
                break
        return "true" if fn(fx.get("value") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
