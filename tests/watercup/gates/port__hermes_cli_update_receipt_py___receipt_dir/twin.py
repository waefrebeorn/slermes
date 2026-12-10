'''twin for hermes_cli/update_receipt.py:_receipt_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_receipt.py"
    PY_FN = "_receipt_dir"
    C_FN = "ur38_receipt_dir_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        import hermes_constants as _hc
        mod = _sys.modules.get("hermes_cli.update_receipt")
        _orig = getattr(_hc, "get_default_hermes_root", None)
        if _orig is not None:
            _hc.get_default_hermes_root = lambda: _P(fx.get("root") or "")
        try:
            return str(mod._receipt_dir())
        finally:
            if _orig is not None:
                _hc.get_default_hermes_root = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
