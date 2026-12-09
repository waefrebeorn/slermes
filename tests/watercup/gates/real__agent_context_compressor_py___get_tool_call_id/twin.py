"""twin for agent/context_compressor.py:_get_tool_call_id."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_get_tool_call_id"
    C_FN = "cc_get_tool_call_id_by_tc2"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        tc = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        return mod.ContextCompressor._get_tool_call_id(tc)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
