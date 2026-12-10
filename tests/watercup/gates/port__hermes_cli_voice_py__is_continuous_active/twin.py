'''twin for hermes_cli/voice.py:is_continuous_active.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/voice.py"
    PY_FN = "is_continuous_active"
    C_FN = "vc38_is_continuous_active_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.voice")
        _orig = getattr(mod, "_continuous_active", None)
        if _orig is not None:
            mod._continuous_active = bool(fx.get("active"))
        try:
            return "true" if mod.is_continuous_active() else "false"
        finally:
            if _orig is not None:
                mod._continuous_active = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
