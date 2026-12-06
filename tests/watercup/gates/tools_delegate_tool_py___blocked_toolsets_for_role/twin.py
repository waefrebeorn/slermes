"""twin for tools/delegate_tool.py:_blocked_toolsets_for_role (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/toolsets.py"
    PY_FN = "_blocked_toolsets_for_role"
    C_FN = "tools_delegate_tool_u_blocked_toolsets_for_role"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
