"""generated twin (rebuild) for acp_adapter/content.py:_is_image_resource"""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "acp_adapter/content.py"
    PY_FN = "_is_image_resource"
    C_FN = "acps_is_image_resource"
    def call(self, inp, inputs, idx=0):
        import json as _j
        try:
            v = _j.loads(inp)
        except Exception:
            v = inp
        r = self._fn(v)
        if isinstance(r, bool):
            return "true" if r else "false"
        return str(r)
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run
