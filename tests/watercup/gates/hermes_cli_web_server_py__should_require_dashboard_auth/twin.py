'''twin for hermes_cli/web_server.py:should_require_dashboard_auth.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "should_require_dashboard_auth"
    C_FN = "ws_should_require_auth_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.web_server")
        _hosts = fx.get("trusted_public_hosts")
        _arg = frozenset(_hosts) if _hosts is not None else None
        return "true" if mod.should_require_dashboard_auth(fx.get("host") or "", _arg) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
