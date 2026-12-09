"""twin for agent/gemini_native_adapter.py:translate_stream_event (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/model-providers/google/interactions.py"
    PY_FN = "translate_stream_event"
    C_FN = "translate_stream_event"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
