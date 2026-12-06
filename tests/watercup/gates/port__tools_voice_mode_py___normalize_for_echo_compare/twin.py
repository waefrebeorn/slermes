"""twin for tools/voice_mode.py:_normalize_for_echo_compare (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/voice_mode_transcript.py"
    PY_FN = "_normalize_for_echo_compare"
    C_FN = "vmd_normalize_for_echo_compare"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
