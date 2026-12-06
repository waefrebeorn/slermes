"""twin for tools/transcription_tools.py:_transcribe_command_stt (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/transcription/command.py"
    PY_FN = "_transcribe_command_stt"
    C_FN = "_transcribe_command_stt"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
