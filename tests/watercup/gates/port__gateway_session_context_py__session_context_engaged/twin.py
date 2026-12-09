'''twin for gateway/session_context.py:session_context_engaged.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/session_context.py"
    PY_FN = "session_context_engaged"
    C_FN = "gsc_engaged_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.session_context")
        _orig = getattr(mod, "_session_context_engaged", None)
        if _orig is not None:
            mod._session_context_engaged = bool(fx.get("engaged"))
        try:
            return "true" if mod.session_context_engaged() else "false"
        finally:
            if _orig is not None:
                mod._session_context_engaged = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
