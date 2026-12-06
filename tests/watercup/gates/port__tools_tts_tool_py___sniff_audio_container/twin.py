"""twin for tools/tts_tool.py:_sniff_audio_container (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/synthesis/delivery.py"
    PY_FN = "_sniff_audio_container"
    C_FN = "tts_sniff_audio_container"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
