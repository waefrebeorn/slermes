"""twin for tools/delegate_tool.py:_apply_summary_budget (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/results.py"
    PY_FN = "_apply_summary_budget"
    C_FN = "tools_delegate_tool_u_apply_summary_budget"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
