'''twin for tools/image_generation_tool.py:_looks_like_absolute_file_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/image_generation_tool.py'
    PY_FN = '_looks_like_absolute_file_path'
    C_FN = 'ig44_looks_like_absolute_file_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.image_generation_tool')
        r = mod._looks_like_absolute_file_path(fx.get("value"))
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
