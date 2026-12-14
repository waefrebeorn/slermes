"""twin for gateway/delivery.py:_classify_dead_from_error_text -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/delivery.py"
    PY_FN = "_classify_dead_from_error_text"
    C_FN = "classify_dead_from_error_text"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
