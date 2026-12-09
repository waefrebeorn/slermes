'''twin for hermes_cli/auth.py:_is_terminal_codex_oauth_refresh_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_is_terminal_codex_oauth_refresh_error"
    C_FN = "au_is_terminal_refresh_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth")
        _exc = mod.AuthError.__new__(mod.AuthError)
        _exc.provider = fx.get("provider")
        _exc.code = fx.get("code")
        _exc.relogin_required = bool(fx.get("relogin_required"))
        _orig = mod.OAUTH_PROVIDER_FLOWS["openai-codex"].terminal_refresh_codes
        object.__setattr__(mod.OAUTH_PROVIDER_FLOWS["openai-codex"], "terminal_refresh_codes", set(fx.get("terminal_codes") or []))
        try:
            return "true" if mod._is_terminal_codex_oauth_refresh_error(_exc) else "false"
        finally:
            object.__setattr__(mod.OAUTH_PROVIDER_FLOWS["openai-codex"], "terminal_refresh_codes", _orig)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
