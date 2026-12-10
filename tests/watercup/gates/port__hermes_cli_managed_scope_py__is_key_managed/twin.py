'''twin for hermes_cli/managed_scope.py:is_key_managed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/managed_scope.py"
    PY_FN = "is_key_managed"
    C_FN = "ms32_is_key_managed_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.managed_scope")
        _orig = getattr(mod, "load_managed_config", None)
        if _orig is not None:
            mod.load_managed_config = lambda: fx.get("config") or {}
        try:
            return "true" if mod.is_key_managed(fx.get("dotted_key") or "") else "false"
        finally:
            if _orig is not None:
                mod.load_managed_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
