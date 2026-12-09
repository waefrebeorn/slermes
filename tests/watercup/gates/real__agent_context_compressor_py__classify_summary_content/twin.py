"""twin for agent/context_compressor.py:classify_summary_content."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "classify_summary_content"
    C_FN = "cc_classify_summary_content_p"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = getattr(mod, "classify_summary_content", None) or getattr(mod.ContextCompressor, "classify_summary_content")
        r = fn(fx.get("content"), bool(fx.get("paraphrased")))
        return r if r else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
