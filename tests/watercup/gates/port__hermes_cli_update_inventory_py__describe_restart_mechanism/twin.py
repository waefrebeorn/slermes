'''twin for hermes_cli/update_inventory.py:describe_restart_mechanism.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_inventory.py"
    PY_FN = "describe_restart_mechanism"
    C_FN = "ui38_describe_restart_mechanism_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.update_inventory")
        _orig = getattr(mod, "_MECHANISM_DESCRIPTIONS", None)
        if _orig is not None:
            mod._MECHANISM_DESCRIPTIONS = fx.get("descriptions") or {}
        try:
            return mod.describe_restart_mechanism(fx.get("mechanism") or "", fx.get("profile") or "")
        finally:
            if _orig is not None:
                mod._MECHANISM_DESCRIPTIONS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
