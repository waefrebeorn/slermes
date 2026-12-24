"""generated twin (rebuild) for gateway/response_filters.py:_strip_edge_silence_punctuation"""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "gateway/response_filters.py"
    PY_FN = "_strip_edge_silence_punctuation"
    C_FN = "gateway_response_filters_u_strip_edge_silence_punctuation"
    def call(self, inp, inputs, idx=0):
        import json as _j
        try:
            v = _j.loads(inp)
        except Exception:
            v = inp
        r = self._fn(v)
        if isinstance(r, bool):
            return "true" if r else "false"
        if r is None:
            return "null"
        return str(r)
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run
