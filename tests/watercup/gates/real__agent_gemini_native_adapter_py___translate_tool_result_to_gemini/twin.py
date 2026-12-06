"""twin for agent/gemini_native_adapter.py:_translate_tool_result_to_gemini (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/model-providers/google/native_adapter.py"
    PY_FN = "_translate_tool_result_to_gemini"
    C_FN = "_translate_tool_result_to_gemini"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
