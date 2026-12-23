'''twin for hermes_cli/web_server.py:_has_valid_query_token.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_has_valid_query_token"
    C_FN = "ws39_has_valid_query_token_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.web_server")
        _o1 = getattr(mod, "_file_tickets", None)
        _o2 = getattr(mod, "_QUERY_TOKEN_API_PATHS", None)
        _o3 = getattr(mod, "_SESSION_TOKEN", None)
        if _o1 is not None:
            mod._file_tickets = _types.SimpleNamespace(redeem=lambda req: bool(fx.get("redeemed")))
        if _o2 is not None:
            mod._QUERY_TOKEN_API_PATHS = frozenset(fx.get("api_paths") or [])
        if _o3 is not None:
            mod._SESSION_TOKEN = fx.get("session_token") or ""
        try:
            _req = _types.SimpleNamespace(query_params={"token": fx.get("token") or ""}, app=_types.SimpleNamespace(state=None))
            return "true" if mod._has_valid_query_token(_req, fx.get("path") or "") else "false"
        finally:
            if _o1 is not None: mod._file_tickets = _o1
            if _o2 is not None: mod._QUERY_TOKEN_API_PATHS = _o2
            if _o3 is not None: mod._SESSION_TOKEN = _o3

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
