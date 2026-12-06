"""twin for tools/delegate_tool.py:_resolve_workspace_hint (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/progress.py"
    PY_FN = "_resolve_workspace_hint"
    C_FN = "_resolve_workspace_hint"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
