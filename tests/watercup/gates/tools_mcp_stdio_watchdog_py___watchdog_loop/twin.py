"""twin for tools/mcp_stdio_watchdog.py:_watchdog_loop (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/a2a/adapter.py"
    PY_FN = "_watchdog_loop"
    C_FN = "tools_mcp_stdio_watchdog_u_watchdog_loop"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
