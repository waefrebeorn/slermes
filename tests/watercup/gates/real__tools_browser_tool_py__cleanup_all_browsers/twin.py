"""twin for tools/browser_tool.py:cleanup_all_browsers (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "browser/session_lifecycle.py"
    PY_FN = "cleanup_all_browsers"
    C_FN = "tools_cleanup_all_browsers"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
