'''twin for hermes_cli/model_normalize.py:_prepend_vendor.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_normalize.py"
    PY_FN = "_prepend_vendor"
    C_FN = "mn33_prepend_vendor_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.model_normalize")
        _orig = getattr(mod, "detect_vendor", None)
        if _orig is not None:
            mod.detect_vendor = lambda n: fx.get("vendor")
        try:
            return mod._prepend_vendor(fx.get("model_name") or "")
        finally:
            if _orig is not None:
                mod.detect_vendor = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
