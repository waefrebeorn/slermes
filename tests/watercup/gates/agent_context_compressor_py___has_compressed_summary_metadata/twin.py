"""twin for agent/context_compressor.py:_has_compressed_summary_metadata (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_has_compressed_summary_metadata"
    C_FN = "cli_agent_context_compressor__has_compressed_summary_metadata"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = mod.ContextCompressor._has_compressed_summary_metadata
        return "true" if fn(fx.get("message")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
