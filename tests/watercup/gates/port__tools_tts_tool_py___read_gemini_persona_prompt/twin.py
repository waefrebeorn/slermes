"""twin for tools/tts_tool.py:_read_gemini_persona_prompt (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/synthesis/providers.py"
    PY_FN = "_read_gemini_persona_prompt"
    C_FN = "tts_tool_read_gemini_persona_prompt"

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
