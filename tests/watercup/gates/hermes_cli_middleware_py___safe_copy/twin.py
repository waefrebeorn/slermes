'''twin for hermes_cli/middleware.py:_safe_copy.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/middleware.py"
    PY_FN = "_safe_copy"
    C_FN = "mw_safe_copy_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.middleware")
        import copy as _copy
        orig = getattr(mod, "deepcopy", None)
        if fx.get("deepcopy_fails") and orig is not None:
            def _boom(_x, _memo=None):
                raise RuntimeError("no deepcopy")
            mod.deepcopy = _boom
        try:
            r = mod._safe_copy(fx.get("payload"))
            return _json.dumps(r)
        finally:
            if orig is not None:
                mod.deepcopy = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
