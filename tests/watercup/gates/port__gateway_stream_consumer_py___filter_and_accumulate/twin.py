"""twin for gateway/stream_consumer.py:_filter_and_accumulate (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/stream_consumer_think.py"
    PY_FN = "_filter_and_accumulate"
    C_FN = "gw_stream_consumer_filter_accumulate"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
