'''twin for hermes_cli/dashboard_auth/native_flow.py:_s256.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/native_flow.py"
    PY_FN = "_s256"
    C_FN = "da_s256_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_auth.native_flow")
        try:
            return mod._s256(fx.get("verifier") or "")
        except ValueError:
            return "exc:ValueError"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
