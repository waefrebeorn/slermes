'''twin for hermes_cli/web_server.py:_has_valid_session_token.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_has_valid_session_token"
    C_FN = "ws_has_valid_token_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.web_server")
        import types as _types
        class _H(dict):
            def get(self, k, d=None):
                for _hk, _hv in self.items():
                    if str(_hk).lower() == str(k).lower():
                        return _hv
                return d
        _req = _types.SimpleNamespace(headers=_H(fx.get("headers") or {}))
        _orig_tok = getattr(mod, "_SESSION_TOKEN", None)
        if _orig_tok is not None:
            mod._SESSION_TOKEN = fx.get("token") or ""
        try:
            return "true" if mod._has_valid_session_token(_req) else "false"
        finally:
            if _orig_tok is not None:
                mod._SESSION_TOKEN = _orig_tok

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
