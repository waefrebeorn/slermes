'''twin for hermes_cli/auth.py:_nous_invoke_jwt_status.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_nous_invoke_jwt_status"
    C_FN = "au_nous_invoke_status_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth")
        _orig = mod.time.time
        mod.time.time = lambda: fx.get("now") or 0.0
        try:
            r = mod._nous_invoke_jwt_status(fx.get("token"), scope=fx.get("scope"), expires_at=fx.get("expires_at"), obtained_at=fx.get("obtained_at"), min_ttl_seconds=fx.get("min_ttl_seconds") if fx.get("min_ttl_seconds") is not None else 120)
        finally:
            mod.time.time = _orig
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
