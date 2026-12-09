"""twin for agent/context_compressor.py:rollback_interrupted_preflight_display_tokens."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "rollback_interrupted_preflight_display_tokens"
    C_FN = "cc_rollback_interrupted_preflight_display_tokens"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj.last_prompt_tokens = fx.get("last_prompt_tokens") or 0
        obj.awaiting_real_usage_after_compression = bool(fx.get("awaiting"))
        obj.rollback_interrupted_preflight_display_tokens(fx.get("value") or 0)
        return str(obj.last_prompt_tokens)

    def norm(self, c, result):
        if isinstance(result, int):
            result = str(result)
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
