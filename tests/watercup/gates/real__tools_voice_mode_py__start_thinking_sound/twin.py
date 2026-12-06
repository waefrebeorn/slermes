"""twin for tools/voice_mode.py:start_thinking_sound (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "start_thinking_sound"
    C_FN = "voice_start_thinking_sound"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
