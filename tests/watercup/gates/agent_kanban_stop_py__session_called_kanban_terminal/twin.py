"""twin for agent/kanban_stop.py:session_called_kanban_terminal."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/kanban_stop.py"
    PY_FN = "session_called_kanban_terminal"
    C_FN = "ks_session_called_terminal"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.kanban_stop")
        return "true" if mod.session_called_kanban_terminal(fx.get("messages")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
