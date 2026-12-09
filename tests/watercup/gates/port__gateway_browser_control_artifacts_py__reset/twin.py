"""twin for gateway/browser_control_artifacts.py:reset (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/turn_tool_tally.py"
    PY_FN = "reset"
    C_FN = "bca_rate_limiter_reset"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
