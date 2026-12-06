"""twin for tools/delegate_tool.py:_handle_control_action (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/registry.py"
    PY_FN = "_handle_control_action"
    C_FN = "_handle_control_action"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
