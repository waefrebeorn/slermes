'''twin for hermes_cli/dashboard_auth/middleware.py:extract_bearer.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/middleware.py"
    PY_FN = "extract_bearer"
    C_FN = "da_extract_bearer"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_auth.middleware")
        import types as _types
        req = _types.SimpleNamespace(headers={"authorization": fx.get("authorization") or ""})
        return mod._extract_bearer(req)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
