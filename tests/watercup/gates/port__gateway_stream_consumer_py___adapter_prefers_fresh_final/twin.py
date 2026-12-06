"""twin for gateway/stream_consumer.py:_adapter_prefers_fresh_final (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/stream_consumer_transport.py"
    PY_FN = "_adapter_prefers_fresh_final"
    C_FN = "sc_adapter_prefers_fresh_final"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
