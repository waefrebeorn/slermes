'''twin for hermes_cli/kanban_diagnostics.py:_aux_slot_explicit.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_diagnostics.py"
    PY_FN = "_aux_slot_explicit"
    C_FN = "kd_aux_slot_explicit_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_diagnostics")
        return "true" if mod._aux_slot_explicit(fx.get("slot")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
