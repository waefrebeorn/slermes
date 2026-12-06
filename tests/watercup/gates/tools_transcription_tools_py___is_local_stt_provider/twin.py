"""twin for tools/transcription_tools.py:_is_local_stt_provider (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/transcription/transcriber.py"
    PY_FN = "_is_local_stt_provider"
    C_FN = "ts_is_local_stt_provider"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
