'''twin for hermes_cli/vercel_auth.py:describe_vercel_auth.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/vercel_auth.py"
    PY_FN = "describe_vercel_auth"
    C_FN = "va_describe_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.vercel_auth")
        import os as _os
        _keys = ["VERCEL_TOKEN", "VERCEL_PROJECT_ID", "VERCEL_TEAM_ID", "VERCEL_OIDC_TOKEN"]
        _orig = {k: _os.environ.get(k) for k in _keys}
        _env = fx.get("env") or {}
        for _k in _keys:
            if _k in _env:
                _os.environ[_k] = _env[_k]
            else:
                _os.environ.pop(_k, None)
        try:
            r = mod.describe_vercel_auth()
            return "%d|%s|%s" % (1 if r.ok else 0, r.label, ";".join(r.detail_lines))
        finally:
            for _k, _v in _orig.items():
                if _v is None:
                    _os.environ.pop(_k, None)
                else:
                    _os.environ[_k] = _v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
