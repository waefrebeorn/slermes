'''twin for hermes_cli/config.py:is_managed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "is_managed"
    C_FN = "cfg_is_managed_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.config")
        orig = getattr(mod, "get_managed_system", None)
        if orig is not None:
            mod.get_managed_system = lambda _home=None: fx.get("system")
        try:
            return "true" if mod.is_managed() else "false"
        finally:
            if orig is not None:
                mod.get_managed_system = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
