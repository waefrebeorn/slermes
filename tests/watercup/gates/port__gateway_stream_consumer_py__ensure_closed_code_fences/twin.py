'''twin for gateway/stream_consumer.py:ensure_closed_code_fences.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/stream_consumer.py"
    PY_FN = "ensure_closed_code_fences"
    C_FN = "sc_ensure_closed_fences_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.stream_consumer")
        return mod.ensure_closed_code_fences(fx.get("text") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
