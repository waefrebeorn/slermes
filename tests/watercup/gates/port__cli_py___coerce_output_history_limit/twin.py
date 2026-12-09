'''twin for cli.py:_coerce_output_history_limit.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_coerce_output_history_limit"
    C_FN = "cli_coerce_history_limit_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("cli")
        return str(mod._coerce_output_history_limit(fx.get("value")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
