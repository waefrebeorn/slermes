"""twin for gateway/message_timestamps.py:_parse_timestamp_prefix -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/message_timestamps.py"
    PY_FN = "_parse_timestamp_prefix"
    C_FN = "mts_parse_timestamp_prefix"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
