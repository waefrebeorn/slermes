"""twin for tools/terminal_tool.py:cleanup_all_environments (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool_lifecycle.py"
    PY_FN = "cleanup_all_environments"
    C_FN = "term_cleanup_all_environments"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
