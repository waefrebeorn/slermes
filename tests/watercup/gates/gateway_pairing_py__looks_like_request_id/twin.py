"""twin for gateway/pairing.py:looks_like_request_id (static)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "looks_like_request_id"
    C_FN = "looks_like_request_id"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.pairing")
        cls = None
        for name in dir(mod):
            o = getattr(mod, name)
            if isinstance(o, type) and hasattr(o, "looks_like_request_id"):
                cls = o
                break
        return "true" if cls.looks_like_request_id(fx.get("value")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
