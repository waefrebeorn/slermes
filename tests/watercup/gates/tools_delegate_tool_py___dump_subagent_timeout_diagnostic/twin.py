"""twin for tools/delegate_tool.py:_dump_subagent_timeout_diagnostic (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/child_run.py"
    PY_FN = "_dump_subagent_timeout_diagnostic"
    C_FN = "tools_delegate_tool_u_dump_subagent_timeout_diagnostic"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
