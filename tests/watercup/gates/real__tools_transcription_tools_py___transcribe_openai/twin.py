"""twin for tools/transcription_tools.py:_transcribe_openai (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/transcription/cloud.py"
    PY_FN = "_transcribe_openai"
    C_FN = "_transcribe_openai"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
