"""twin for tools/tts_tool.py:_drain (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/session_prompt_hooks.py"
    PY_FN = "_drain"
    C_FN = "_drain"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
