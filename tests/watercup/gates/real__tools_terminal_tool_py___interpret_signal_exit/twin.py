"""twin for tools/terminal_tool.py:_interpret_signal_exit (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool_result.py"
    PY_FN = "_interpret_signal_exit"
    C_FN = "_interpret_signal_exit"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
