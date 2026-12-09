'''twin for hermes_cli/auth.py:_qwen_access_token_is_expiring.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_qwen_access_token_is_expiring"
    C_FN = "au_qwen_expiring_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth")
        _orig = mod.time.time
        mod.time.time = lambda: fx.get("now") or 0.0
        try:
            _s = fx.get("skew_seconds")
            return "true" if mod._qwen_access_token_is_expiring(fx.get("expiry_date_ms"), 120 if _s is None else _s) else "false"
        finally:
            mod.time.time = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
