'''twin for hermes_cli/web_server.py:_build_sidecar_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_build_sidecar_url"
    C_FN = "wsc39_build_sidecar_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_chat as _chat
        _orig = getattr(_chat, "_server_internal_ws_url", None)
        if _orig is not None:
            _chat._server_internal_ws_url = lambda path, channel = None: fx.get("url")
        try:
            _r = _chat._build_sidecar_url(fx.get("channel") or "")
            return "null" if _r is None else _r
        finally:
            if _orig is not None:
                _chat._server_internal_ws_url = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
