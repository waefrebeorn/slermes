"""twin for gateway/run.py:_transcribe_pending_audio_event_once (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_inbound_transcription.py"
    PY_FN = "_transcribe_pending_audio_event_once"
    C_FN = "grun_u_transcribe_pending_audio_event_once"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
