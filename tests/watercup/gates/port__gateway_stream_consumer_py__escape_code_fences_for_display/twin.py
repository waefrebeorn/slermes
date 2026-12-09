'''twin for gateway/stream_consumer_fences.py:escape_code_fences_for_display.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/stream_consumer_fences.py"
    PY_FN = "escape_code_fences_for_display"
    C_FN = "sc_escape_fences_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.stream_consumer_fences")
        return mod.escape_code_fences_for_display(fx.get("text") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
