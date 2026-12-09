"""twin for agent/context_compressor.py:has_content_to_compress (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "has_content_to_compress"
    C_FN = "cc_has_content_to_compress"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        if isinstance(fx, dict) and fx.get("messages_hex"):
            msgs = _json.loads(bytes.fromhex(fx["messages_hex"]).decode("utf-8"))
        else:
            msgs = fx
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor(model="m", config_context_length=100000,
                                    quiet_mode=True)
        return "true" if obj.has_content_to_compress(msgs) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
