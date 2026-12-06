"""twin for tools/delegate_tool.py:_inherit_parent_capabilities (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/config.py"
    PY_FN = "_inherit_parent_capabilities"
    C_FN = "_inherit_parent_capabilities"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
