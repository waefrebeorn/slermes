"""twin for tools/transcription_tools.py:_join_confident_segments (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/transcription/local.py"
    PY_FN = "_join_confident_segments"
    C_FN = "_join_confident_segments"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
