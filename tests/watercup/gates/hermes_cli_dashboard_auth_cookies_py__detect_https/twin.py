'''twin for hermes_cli/dashboard_auth/cookies.py:detect_https.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/cookies.py"
    PY_FN = "detect_https"
    C_FN = "da_detect_https"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_auth.cookies")
        import types as _types
        req = _types.SimpleNamespace(url=_types.SimpleNamespace(scheme=fx.get("scheme") or ""))
        return "true" if mod.detect_https(req) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
