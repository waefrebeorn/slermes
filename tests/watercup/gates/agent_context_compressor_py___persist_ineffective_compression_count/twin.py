"""twin for agent/context_compressor.py:_persist_ineffective_compression_count."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_persist_ineffective_compression_count"
    C_FN = "cc_flow_persist_ineffective_compression_count"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj._session_id = fx.get("session_id") or ""
        obj._session_db = None
        obj._persistence = None
        obj._ineffective_compression_count = fx.get("initial") or 0
        obj._fallback_compression_streak = fx.get("initial") or 0
        writes = [[]]

        class _DB:
            def get_compression_ineffective_count(self, sid):
                if fx.get("raise"):
                    raise RuntimeError("db down")
                return fx.get("stored")

            def get_compression_fallback_streak(self, sid):
                if fx.get("raise"):
                    raise RuntimeError("db down")
                return fx.get("stored")

            def set_compression_ineffective_count(self, sid, value):
                if fx.get("raise"):
                    raise RuntimeError("db down")
                writes[0].append((sid, value))

            def set_compression_fallback_streak(self, sid, value):
                if fx.get("raise"):
                    raise RuntimeError("db down")
                writes[0].append((sid, value))

        obj._session_db = _DB()
        obj._persistence = None
        fn = getattr(obj, "_persist_ineffective_compression_count")
        result = fn()
        w = writes[0]
        return "%s|%s|%s" % ("true" if w else "false", len(w), w[0][1] if w else -999)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
