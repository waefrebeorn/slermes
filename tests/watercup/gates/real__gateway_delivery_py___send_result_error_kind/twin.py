"""twin for gateway/delivery.py:_send_result_error_kind -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/delivery.py"
    PY_FN = "_send_result_error_kind"
    C_FN = "send_result_error_kind"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
