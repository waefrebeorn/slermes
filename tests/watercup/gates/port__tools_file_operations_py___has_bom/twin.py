'''twin for tools/file_operations.py:_has_bom.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_has_bom"
    C_FN = "fo43_has_bom_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.file_operations")
        return "true" if mod._has_bom(fx.get("text")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
