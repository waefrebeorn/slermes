'''twin for hermes_cli/timeouts.py:_coerce_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/timeouts.py"
    PY_FN = "_coerce_timeout"
    C_FN = "to37_coerce_timeout_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.timeouts")
        _r = mod._coerce_timeout(fx.get("raw"))
        return "null" if _r is None else repr(_r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
