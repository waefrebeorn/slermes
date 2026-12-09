'''twin for hermes_cli/web_server.py:_is_accepted_host.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_is_accepted_host"
    C_FN = "ws_is_accepted_host_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.web_server")
        _hosts = fx.get("trusted_public_hosts")
        return "true" if mod._is_accepted_host(fx.get("host_header") or "", fx.get("bound_host") or "", frozenset(_hosts) if _hosts is not None else frozenset(), bool(fx.get("loopback_companion"))) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
