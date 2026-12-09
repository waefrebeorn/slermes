"""twin for agent/context_compressor.py:_reasoning_details_text_chars."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_reasoning_details_text_chars"
    C_FN = "cc_reasoning_details_text_chars"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = getattr(mod, "_reasoning_details_text_chars", None) or getattr(mod.ContextCompressor, "_reasoning_details_text_chars")
        return str(fn(fx.get("value")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
