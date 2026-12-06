"""twin for gateway/run.py:_transcribe_and_echo_pending_voice (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_inbound_transcription.py"
    PY_FN = "_transcribe_and_echo_pending_voice"
    C_FN = "grun_u_transcribe_and_echo_pending_voice"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
