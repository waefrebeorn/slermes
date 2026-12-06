"""twin for tools/voice_mode.py:is_whisper_hallucination (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/voice_mode_transcript.py"
    PY_FN = "is_whisper_hallucination"
    C_FN = "is_whisper_hallucination"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
