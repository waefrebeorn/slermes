'''twin for gateway/config.py:_getenv.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/config.py"
    PY_FN = "_getenv"
    C_FN = "gwcfg_getenv_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.config")
        import os as _os
        _orig_scope = getattr(mod, "current_secret_scope", None)
        _orig_secret = getattr(mod, "_get_secret", None)
        if _orig_scope is not None:
            mod.current_secret_scope = (lambda: object()) if fx.get("scope_active") else (lambda: None)
        if _orig_secret is not None:
            mod._get_secret = lambda _n, _d=None: fx.get("scope_val")
        _orig_env = _os.environ.get(fx.get("name") or "")
        _env = fx.get("env") or {}
        if (fx.get("name") or "") in _env:
            _os.environ[fx.get("name")] = _env[fx.get("name")]
        else:
            _os.environ.pop(fx.get("name") or "", None)
        try:
            r = mod._getenv(fx.get("name") or "", fx.get("default"))
            return "null" if r is None else r
        finally:
            if _orig_scope is not None:
                mod.current_secret_scope = _orig_scope
            if _orig_secret is not None:
                mod._get_secret = _orig_secret
            if _orig_env is None:
                _os.environ.pop(fx.get("name") or "", None)
            else:
                _os.environ[fx.get("name")] = _orig_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
