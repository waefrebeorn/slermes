"""twin for gateway/delivery.py:_filter_silence_narration_enabled -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/delivery.py"
    PY_FN = "_filter_silence_narration_enabled"
    C_FN = "filter_silence_narration_enabled"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
