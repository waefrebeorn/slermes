"""twin for agent/context_compressor.py:_load_fallback_compression_streak."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor_durable.py"
    PY_FN = "_load_fallback_compression_streak"
    C_FN = "cc_flow_load_fallback_compression_streak"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = self._mod
        # the method lives on DurableStateMixin in agent/context_compressor_durable.py; ContextCompressor is
        # defined in agent/context_compressor.py and is not an attribute of this module (AttributeError on
        # every input -> GATE DEFECT, one flat cup)
        obj = mod.DurableStateMixin.__new__(mod.DurableStateMixin)
        obj._session_id = fx.get("session_id") or ""
        obj._persistence = None
        obj._ineffective_compression_count = fx.get("initial") or 0
        obj._fallback_compression_streak = fx.get("initial") or 0

        class _DB:
            def get_compression_ineffective_count(self, sid):
                if fx.get("raise"):
                    raise RuntimeError("db down")
                return fx.get("stored")

            def get_compression_fallback_streak(self, sid):
                if fx.get("raise"):
                    raise RuntimeError("db down")
                return fx.get("stored")

        obj._session_db = _DB()
        fn = getattr(obj, "_load_fallback_compression_streak")
        fn()
        return str(obj._ineffective_compression_count) + "|" + str(obj._fallback_compression_streak)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
