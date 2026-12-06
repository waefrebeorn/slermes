"""twin for gateway/session.py:advance_compression_session (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/session_transcript.py"
    PY_FN = "advance_compression_session"
    C_FN = "advance_compression_session"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
