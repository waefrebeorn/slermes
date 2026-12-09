"""twin for agent/context_compressor.py:_transcript_has_real_user_turn."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_transcript_has_real_user_turn"
    C_FN = "cc_transcript_has_real_user_turn"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        fn = getattr(mod, "_transcript_has_real_user_turn", None) or getattr(mod.ContextCompressor, "_transcript_has_real_user_turn")
        return "true" if fn(fx.get("messages") or []) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
