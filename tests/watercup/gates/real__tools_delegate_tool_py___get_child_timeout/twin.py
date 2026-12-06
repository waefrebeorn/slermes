"""twin for tools/delegate_tool.py:_get_child_timeout (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/config.py"
    PY_FN = "_get_child_timeout"
    C_FN = "delegate_get_child_timeout"

    def norm(self, c, result):
        c.valstr("%.17g" % float(result))


_t = _Twin()
trace = _t.trace
run = _t.run
