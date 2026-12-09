"""twin for agent/context_compressor.py:_load_ineffective_compression_count."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_load_ineffective_compression_count"
    C_FN = "cc_flow_load_ineffective_compression_count"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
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
        fn = getattr(obj, "_load_ineffective_compression_count")
        fn()
        return str(obj._ineffective_compression_count) + "|" + str(obj._fallback_compression_streak)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
