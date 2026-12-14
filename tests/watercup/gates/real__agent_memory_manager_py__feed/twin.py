"""twin for agent/memory_manager.py:feed -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/memory_manager.py"
    PY_FN = "feed"
    C_FN = "mgr_scrubber_feed"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
