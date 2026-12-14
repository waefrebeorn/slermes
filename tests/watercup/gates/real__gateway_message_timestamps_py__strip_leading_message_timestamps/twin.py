"""twin for gateway/message_timestamps.py:strip_leading_message_timestamps -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/message_timestamps.py"
    PY_FN = "strip_leading_message_timestamps"
    C_FN = "mts_strip_leading_message_timestamps"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
