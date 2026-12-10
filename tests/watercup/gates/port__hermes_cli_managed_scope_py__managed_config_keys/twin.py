'''twin for hermes_cli/managed_scope.py:managed_config_keys.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/managed_scope.py"
    PY_FN = "managed_config_keys"
    C_FN = "ms32_managed_config_keys_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.managed_scope")
        _orig = getattr(mod, "load_managed_config", None)
        if _orig is not None:
            mod.load_managed_config = lambda: fx.get("config") or {}
        try:
            return ",".join(sorted(mod.managed_config_keys()))
        finally:
            if _orig is not None:
                mod.load_managed_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
