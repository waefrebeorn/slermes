"""twin for tools/browser_tool.py:cleanup_browser (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "browser/session_lifecycle.py"
    PY_FN = "cleanup_browser"
    C_FN = "cleanup_browser"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
