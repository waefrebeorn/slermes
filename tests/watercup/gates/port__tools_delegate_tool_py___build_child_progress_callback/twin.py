"""twin for tools/delegate_tool.py:_build_child_progress_callback (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/progress.py"
    PY_FN = "_build_child_progress_callback"
    C_FN = "tools_delegate_tool_u_build_child_progress_callback"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
