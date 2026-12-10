'''twin for tools/fuzzy_match.py:_leading_whitespace.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/fuzzy_match.py'
    PY_FN = '_leading_whitespace'
    C_FN = 'fm44_leading_whitespace_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.fuzzy_match')
        return mod._leading_whitespace(fx.get("line") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
