"""twin for tools/tts_tool.py:_apply_xai_auto_speech_tags (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/synthesis/providers.py"
    PY_FN = "_apply_xai_auto_speech_tags"
    C_FN = "tts_tool_apply_xai_auto_speech_tags"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
