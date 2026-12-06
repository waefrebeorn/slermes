"""twin for tools/delegate_tool.py:_sanitize_tool_target (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/results.py"
    PY_FN = "_sanitize_tool_target"
    C_FN = "dlg_sanitize_tool_target"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
