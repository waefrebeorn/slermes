"""twin for tools/browser_tool.py:_session_expiry_timestamp (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "browser/session_lifecycle.py"
    PY_FN = "_session_expiry_timestamp"
    C_FN = "browser_tool_session_expiry_timestamp"

    def norm(self, c, result):
        c.valstr("%.17g" % float(result))


_t = _Twin()
trace = _t.trace
run = _t.run
