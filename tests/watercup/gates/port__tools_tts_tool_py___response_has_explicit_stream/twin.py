"""twin for tools/tts_tool.py:_response_has_explicit_stream (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/synthesis/providers.py"
    PY_FN = "_response_has_explicit_stream"
    C_FN = "tts_response_has_explicit_stream"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
