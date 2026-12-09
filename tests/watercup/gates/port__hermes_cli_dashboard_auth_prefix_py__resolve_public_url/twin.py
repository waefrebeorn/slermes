'''twin for hermes_cli/dashboard_auth/prefix.py:resolve_public_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/prefix.py"
    PY_FN = "resolve_public_url"
    C_FN = "px26_resolve_public_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types, os as _os
        mod = _sys.modules.get("hermes_cli.dashboard_auth.prefix")
        _orig_env = _os.environ.get("HERMES_DASHBOARD_PUBLIC_URL")
        _os.environ["HERMES_DASHBOARD_PUBLIC_URL"] = fx.get("env_raw") or ""
        _orig_load = mod._load_dashboard_section
        _cfg = fx.get("config")
        def _fake_load():
            _sec = _cfg.get("dashboard") if isinstance(_cfg, dict) else None
            return _sec if isinstance(_sec, dict) else {}
        mod._load_dashboard_section = _fake_load
        _state = None
        if fx.get("has_own"):
            _state = _types.SimpleNamespace(listener_public_url=fx.get("own") or "")
        try:
            return mod.resolve_public_url(_state)
        finally:
            mod._load_dashboard_section = _orig_load
            if _orig_env is None:
                _os.environ.pop("HERMES_DASHBOARD_PUBLIC_URL", None)
            else:
                _os.environ["HERMES_DASHBOARD_PUBLIC_URL"] = _orig_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
