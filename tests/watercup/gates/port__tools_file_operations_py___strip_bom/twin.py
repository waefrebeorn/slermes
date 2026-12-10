'''twin for tools/file_operations.py:_strip_bom.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_strip_bom"
    C_FN = "fo43_strip_bom_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.file_operations")
        _t, _had = mod._strip_bom(fx.get("text") or "")
        return "%s|%s" % (_t, str(_had).lower())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
