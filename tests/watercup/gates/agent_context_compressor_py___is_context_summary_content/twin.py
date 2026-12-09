"""twin for agent/context_compressor.py:_is_context_summary_content (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_is_context_summary_content"
    C_FN = "cli_agent_context_compressor__is_context_summary_content"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = mod.ContextCompressor._is_context_summary_content
        return "true" if fn(fx.get("content")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
