'''twin for tools/open_preview_tool.py:_normalize_target.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/open_preview_tool.py'
    PY_FN = '_normalize_target'
    C_FN = 'opt44_normalize_target_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.open_preview_tool')
        return mod._normalize_target(fx.get("raw") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
