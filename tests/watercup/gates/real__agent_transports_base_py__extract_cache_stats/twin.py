"""twin for agent/transports/base.py:extract_cache_stats -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transports/base.py"
    PY_FN = "extract_cache_stats"
    C_FN = "trb_extract_cache_stats"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
