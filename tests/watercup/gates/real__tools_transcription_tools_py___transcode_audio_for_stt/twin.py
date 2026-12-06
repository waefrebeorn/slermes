"""twin for tools/transcription_tools.py:_transcode_audio_for_stt (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/transcription/audio.py"
    PY_FN = "_transcode_audio_for_stt"
    C_FN = "_transcode_audio_for_stt"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
