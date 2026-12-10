'''twin for hermes_cli/setup.py:_sanitize_pasted_input.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/setup.py"
    PY_FN = "_sanitize_pasted_input"
    C_FN = "su37_sanitize_pasted_input_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.setup")
        _v = fx.get("value")
        _r = mod._sanitize_pasted_input(_v)
        return "null" if _r is None else _r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
