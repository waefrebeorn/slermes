"""twin for agent/context_compressor.py:_record_ineffective_compression_verdict."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_record_ineffective_compression_verdict"
    C_FN = "cc_flow_record_ineffective_compression_verdict"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj._session_id = fx.get("session_id") or ""
        obj._ineffective_compression_count = fx.get("current") or 0
        obj._session_db = None
        obj._persistence = None
        writes = []

        class _DB:
            def set_compression_ineffective_count(self, sid, value):
                writes.append(value)

        obj._session_db = _DB()
        obj._record_ineffective_compression_verdict(fx.get("count") or 0)
        return "%s|%s|%s" % (obj._ineffective_compression_count, len(writes),
                             writes[0] if writes else -999)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
