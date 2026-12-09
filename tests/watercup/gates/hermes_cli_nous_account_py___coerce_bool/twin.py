'''twin for hermes_cli/nous_account.py:_coerce_bool.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "_coerce_bool"
    C_FN = "na_coerce_bool_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.nous_account")
        r = mod._coerce_bool(fx.get("value"))
        return "null" if r is None else ("true" if r else "false")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
