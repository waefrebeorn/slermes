'''twin for hermes_cli/dashboard_auth/request_utils.py:access_token_max_age.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/request_utils.py"
    PY_FN = "access_token_max_age"
    C_FN = "da_access_token_max_age"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_auth.request_utils")
        import types as _types
        sess = _types.SimpleNamespace(expires_at=fx.get("expires_at"))
        orig = getattr(mod, "time", None)
        fake = _types.SimpleNamespace(time=lambda: fx.get("now") or 0)
        if orig is not None:
            mod.time = fake
        try:
            return str(mod.access_token_max_age(sess))
        finally:
            if orig is not None:
                mod.time = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
