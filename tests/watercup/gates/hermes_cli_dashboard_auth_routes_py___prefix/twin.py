'''twin for hermes_cli/dashboard_auth/routes.py:_prefix.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/routes.py"
    PY_FN = "_prefix"
    C_FN = "da_prefix_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_auth.routes")
        import types as _types
        req = _types.SimpleNamespace(headers={"x-forwarded-prefix": fx.get("x_forwarded_prefix")})
        return mod._prefix(req)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
