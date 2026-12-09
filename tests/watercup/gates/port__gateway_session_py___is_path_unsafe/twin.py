'''twin for gateway/session.py:_is_path_unsafe.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/session.py"
    PY_FN = "_is_path_unsafe"
    C_FN = "gsess_is_path_unsafe_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.session")
        _s = fx.get("strict")
        return "true" if mod._is_path_unsafe(fx.get("value"), strict=True if _s is None else bool(_s)) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
