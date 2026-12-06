"""twin for tools/voice_mode.py:_termux_microphone_command (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "_termux_microphone_command"
    C_FN = "_termux_microphone_command"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
