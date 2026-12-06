"""twin for tools/delegate_tool.py:_run_single_child (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/spawn.py"
    PY_FN = "_run_single_child"
    C_FN = "tools_delegate_tool_u_run_single_child"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
