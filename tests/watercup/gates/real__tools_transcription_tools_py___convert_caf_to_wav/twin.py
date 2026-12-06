"""twin for tools/transcription_tools.py:_convert_caf_to_wav (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/transcription/audio.py"
    PY_FN = "_convert_caf_to_wav"
    C_FN = "_convert_caf_to_wav"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
