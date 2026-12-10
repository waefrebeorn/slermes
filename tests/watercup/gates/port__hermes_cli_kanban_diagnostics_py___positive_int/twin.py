'''twin for hermes_cli/kanban_diagnostics.py:_positive_int.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_diagnostics.py"
    PY_FN = "_positive_int"
    C_FN = "kdg31_positive_int_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_diagnostics")
        return str(mod._positive_int(fx.get("value"), fx.get("default") or 0))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
