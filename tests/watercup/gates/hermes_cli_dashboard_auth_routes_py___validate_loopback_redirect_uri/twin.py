'''twin for hermes_cli/dashboard_auth/routes.py:_validate_loopback_redirect_uri.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/routes.py"
    PY_FN = "_validate_loopback_redirect_uri"
    C_FN = "da_validate_loopback_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_auth.routes")
        try:
            return mod._validate_loopback_redirect_uri(fx.get("raw") or "")
        except Exception as e:
            return "exc:%s" % getattr(e, "detail", str(e))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
