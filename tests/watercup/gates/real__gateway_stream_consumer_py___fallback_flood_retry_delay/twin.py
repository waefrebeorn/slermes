"""twin for gateway/stream_consumer.py:_fallback_flood_retry_delay (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/stream_consumer_fallback.py"
    PY_FN = "_fallback_flood_retry_delay"
    C_FN = "_fallback_flood_retry_delay"

    def norm(self, c, result):
        c.valstr("%.17g" % float(result))


_t = _Twin()
trace = _t.trace
run = _t.run
