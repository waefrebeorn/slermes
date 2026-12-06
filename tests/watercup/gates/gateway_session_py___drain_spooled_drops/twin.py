"""twin for gateway/session.py:_drain_spooled_drops (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/session_transcript.py"
    PY_FN = "_drain_spooled_drops"
    C_FN = "session_drain_spooled_drops"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
