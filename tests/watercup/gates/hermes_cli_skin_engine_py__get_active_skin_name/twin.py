'''twin for hermes_cli/skin_engine.py:get_active_skin_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/skin_engine.py"
    PY_FN = "get_active_skin_name"
    C_FN = "se_get_active_skin_name_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.skin_engine")
        orig = getattr(mod, "_active_skin_name", None)
        mod._active_skin_name = fx.get("skin_name") or "default"
        try:
            return mod.get_active_skin_name()
        finally:
            if orig is not None:
                mod._active_skin_name = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
