"""twin for agent/context_compressor.py:_content_length_for_budget."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_content_length_for_budget"
    C_FN = "cc_content_length_for_budget"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = getattr(mod, "_content_length_for_budget", None) or getattr(mod.ContextCompressor, "_content_length_for_budget")
        return str(fn(fx.get("content")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
