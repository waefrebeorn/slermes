"""twin for agent/context_compressor.py:_compression_block_reason (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_compression_block_reason"
    C_FN = "ctxc_u_compression_block_reason"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        now = _time.monotonic()
        obj._summary_failure_cooldown_until = (
            now + fx["cooldown_in"] if fx.get("cooldown_in") is not None else 0.0)
        obj._structural_no_op_backoff_until = (
            now + fx["structural_in"] if fx.get("structural_in") is not None else 0.0)
        obj._ineffective_compression_count = fx.get("ineffective") or 0
        obj._fallback_compression_streak = fx.get("fallback_streak") or 0
        r = obj._compression_block_reason(
            ignore_cooldown=bool(fx.get("ignore_cooldown")))
        return r or ""

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
