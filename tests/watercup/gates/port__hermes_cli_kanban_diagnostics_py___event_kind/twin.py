'''twin for hermes_cli/kanban_diagnostics.py:_event_kind.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_diagnostics.py"
    PY_FN = "_event_kind"
    C_FN = "kdg31_event_kind_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_diagnostics")
        # the reference returns whatever the row held (an int stays an int); the C
        # renders it with str() semantics, so project it here rather than cup a raw int
        return str(mod._event_kind(fx.get("ev") or {}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
