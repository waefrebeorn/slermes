'''twin for tools/clarify_gateway.py:has_pending.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/clarify_gateway.py"
    PY_FN = "has_pending"
    C_FN = "cg41_has_pending_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.clarify_gateway")
        _o1 = getattr(mod, "_entries", None)
        _o2 = getattr(mod, "_session_index", None)
        if _o1 is not None: mod._entries = fx.get("entries") or {}
        if _o2 is not None: mod._session_index = fx.get("index") or {}
        try:
            return "true" if mod.has_pending(fx.get("session_key") or "") else "false"
        finally:
            if _o1 is not None: mod._entries = _o1
            if _o2 is not None: mod._session_index = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
