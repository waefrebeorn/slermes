"""twin for tools/browser_cdp_tool.py:_redact_cdp_output -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/browser_cdp_tool.py"
    PY_FN = "_redact_cdp_output"
    C_FN = "browser_cdp_tool__redact_cdp_output"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
