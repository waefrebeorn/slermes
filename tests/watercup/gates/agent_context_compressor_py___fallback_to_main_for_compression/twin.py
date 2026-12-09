"""twin for agent/context_compressor.py:_fallback_to_main_for_compression."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_fallback_to_main_for_compression"
    C_FN = "cc_flow_fallback_to_main_for_compression"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj.summary_model = fx.get("summary_model") or ""
        obj._last_aux_resolved_model = fx.get("_last_aux_resolved_model") or ""
        obj.model = "main-model"
        obj._active_compression_telemetry = fx.get("telemetry")
        obj._summary_failure_cooldown_until = 9999999999.0

        def _clear():
            obj._summary_failure_cooldown_until = 0.0

        obj._clear_compression_failure_cooldown = _clear
        obj._fallback_to_main_for_compression(
            RuntimeError(fx.get("error") or ""), fx.get("reason") or "",
            fx.get("failed_model"))
        tele = obj._active_compression_telemetry or {}
        fm = obj._last_aux_model_failure_model
        return "%s|%s|%s|%s|%s|%s" % (
            "true" if obj._summary_model_fallen_back else "false",
            obj._last_aux_model_failure_error,
            fm if fm else "null",
            obj.summary_model,
            "true" if tele.get("fallback_used") else "false",
            tele.get("failure_class") or "null")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
