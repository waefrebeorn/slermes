'''twin for hermes_cli/auth.py:has_usable_secret.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "has_usable_secret"
    C_FN = "au_has_usable_secret_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth")
        _m = fx.get("min_length")
        return "true" if mod.has_usable_secret(fx.get("value"), min_length=4 if _m is None else _m) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
