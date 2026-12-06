"""twin for gateway/run.py:_pending_event_audio_paths (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_inbound_transcription.py"
    PY_FN = "_pending_event_audio_paths"
    C_FN = "grun_u_pending_event_audio_paths"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
