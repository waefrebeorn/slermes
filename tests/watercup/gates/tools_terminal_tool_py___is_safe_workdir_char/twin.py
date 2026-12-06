"""twin for tools/terminal_tool.py:_is_safe_workdir_char (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool_guards.py"
    PY_FN = "_is_safe_workdir_char"
    C_FN = "termtool_is_safe_workdir_char"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
