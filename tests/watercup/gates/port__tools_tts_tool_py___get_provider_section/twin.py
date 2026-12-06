"""twin for tools/tts_tool.py:_get_provider_section (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/command_provider.py"
    PY_FN = "_get_provider_section"
    C_FN = "tts_tool_get_provider_section"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
