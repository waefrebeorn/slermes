'''twin for hermes_cli/web_server.py:_ws_auth_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_ws_auth_mode"
    C_FN = "wsc40_ws_auth_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server as _ws
        import hermes_cli.web_server_chat as _chat
        _o1 = getattr(_chat, "_LOOPBACK_HOSTS", None)
        if _o1 is not None:
            _chat._LOOPBACK_HOSTS = frozenset(fx.get("loopback_hosts") or [])
        _ob_ar = getattr(_ws.app.state, "auth_required", None)
        _ob_bh = getattr(_ws.app.state, "bound_host", None)
        _ws.app.state.auth_required = bool(fx.get("auth_required"))
        _ws.app.state.bound_host = fx.get("bound_host")
        try:
            return _chat._ws_auth_mode()
        finally:
            if _o1 is not None:
                _chat._LOOPBACK_HOSTS = _o1
            _ws.app.state.auth_required = _ob_ar
            _ws.app.state.bound_host = _ob_bh

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
