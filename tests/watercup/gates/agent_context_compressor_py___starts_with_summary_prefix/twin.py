"""twin for agent/context_compressor.py:_starts_with_summary_prefix (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_starts_with_summary_prefix"
    C_FN = "cc_starts_with_summary_prefix"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = mod.ContextCompressor._starts_with_summary_prefix
        return "true" if fn(fx.get("text") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
