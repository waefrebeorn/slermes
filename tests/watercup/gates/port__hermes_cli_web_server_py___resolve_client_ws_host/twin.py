'''twin for hermes_cli/web_server.py:_resolve_client_ws_host.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_resolve_client_ws_host"
    C_FN = "wsc40_resolve_client_ws_host_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        import hermes_cli.web_server as _ws
        import hermes_cli.web_server_chat as _chat
        _o1 = _os.environ.get("HERMES_DASHBOARD_WS_HOST")
        if fx.get("env") is None:
            _os.environ.pop("HERMES_DASHBOARD_WS_HOST", None)
        else:
            _os.environ["HERMES_DASHBOARD_WS_HOST"] = fx.get("env")
        _o2 = getattr(_chat, "_WILDCARD_HOSTS", None)
        if _o2 is not None:
            _chat._WILDCARD_HOSTS = frozenset(fx.get("wildcards") or [])
        _orig_bh = getattr(_ws.app.state, "bound_host", None)
        _ws.app.state.bound_host = fx.get("bound_host")
        try:
            _r = _chat._resolve_client_ws_host()
            return "null" if _r is None else _r
        finally:
            if _o1 is None:
                _os.environ.pop("HERMES_DASHBOARD_WS_HOST", None)
            else:
                _os.environ["HERMES_DASHBOARD_WS_HOST"] = _o1
            if _o2 is not None:
                _chat._WILDCARD_HOSTS = _o2
            _ws.app.state.bound_host = _orig_bh

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
