"""twin for gateway/run.py:_save_voice_modes (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_voice.py"
    PY_FN = "_save_voice_modes"
    C_FN = "_save_voice_modes"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
