"""twin for tools/transcription_tools.py:_validate_audio_source_file (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/transcription/audio.py"
    PY_FN = "_validate_audio_source_file"
    C_FN = "_validate_audio_source_file"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
