"""twin for agent/retry_utils.py:_error_text -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/retry_utils.py"
    PY_FN = "_error_text"
    C_FN = "rtu_error_text"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
