"""twin for agent/context_compressor.py:_sanitize_tool_pairs (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_sanitize_tool_pairs"
    C_FN = "_sanitize_tool_pairs"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        if isinstance(fx, dict) and fx.get("messages_hex"):
            msgs = _json.loads(bytes.fromhex(fx["messages_hex"]).decode("utf-8"))
        else:
            msgs = fx
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj.quiet_mode = True
        result = obj._sanitize_tool_pairs(msgs)
        return _json.dumps(result, separators=(",", ":"), ensure_ascii=False)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
