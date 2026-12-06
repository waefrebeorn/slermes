"""twin for tools/tts_tool.py:_synthesize_to_tmp (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/synthesis/speaker.py"
    PY_FN = "_synthesize_to_tmp"
    C_FN = "_synthesize_to_tmp"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
