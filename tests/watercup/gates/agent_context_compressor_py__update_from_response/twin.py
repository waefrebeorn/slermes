"""twin for agent/context_compressor.py:update_from_response (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "update_from_response"
    C_FN = "cc_update_from_response"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj.threshold_tokens = fx.get("threshold_tokens") or 0
        obj._ineffective_compression_count = fx.get("ineffective") or 0
        obj._verify_compaction_cleared_threshold = bool(fx.get("verify"))
        obj.awaiting_real_usage_after_compression = bool(fx.get("awaiting"))
        obj._provider_omits_usage = bool(fx.get("omits"))
        obj.last_real_prompt_tokens = None
        obj.quiet_mode = True

        def _record_verdict(count):
            obj._ineffective_compression_count = count

        obj._record_ineffective_compression_verdict = _record_verdict
        obj.update_from_response(fx.get("usage") or {})
        real = obj.last_real_prompt_tokens
        return "%s|%s|%s|%s|%s|%s|%s|%s" % (
            obj.last_prompt_tokens, obj.last_completion_tokens,
            obj.last_total_tokens,
            real if real is not None else "null",
            obj._ineffective_compression_count,
            "true" if obj._verify_compaction_cleared_threshold else "false",
            "true" if obj.awaiting_real_usage_after_compression else "false",
            "true" if obj._provider_omits_usage else "false")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
