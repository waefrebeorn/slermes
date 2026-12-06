"""twin for tools/delegate_tool.py:_build_child_system_prompt (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/progress.py"
    PY_FN = "_build_child_system_prompt"
    C_FN = "_build_child_system_prompt"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
