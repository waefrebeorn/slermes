"""twin for tools/terminal_tool.py:_rewrite_compound_background (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool_sudo.py"
    PY_FN = "_rewrite_compound_background"
    C_FN = "_rewrite_compound_background"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
