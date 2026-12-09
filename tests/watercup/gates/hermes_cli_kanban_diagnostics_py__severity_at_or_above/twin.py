'''twin for hermes_cli/kanban_diagnostics.py:severity_at_or_above.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_diagnostics.py"
    PY_FN = "severity_at_or_above"
    C_FN = "kd_severity_at_or_above_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_diagnostics")
        return "true" if mod.severity_at_or_above(fx.get("severity"), fx.get("threshold")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
