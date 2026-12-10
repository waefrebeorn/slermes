'''twin for hermes_cli/managed_scope.py:is_env_managed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/managed_scope.py"
    PY_FN = "is_env_managed"
    C_FN = "ms32_is_env_managed_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.managed_scope")
        _orig = getattr(mod, "load_managed_env", None)
        if _orig is not None:
            mod.load_managed_env = lambda: fx.get("env") or {}
        try:
            return "true" if mod.is_env_managed(fx.get("name") or "") else "false"
        finally:
            if _orig is not None:
                mod.load_managed_env = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
