'''twin for tools/fuzzy_match.py:_format_match_locations.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/fuzzy_match.py'
    PY_FN = '_format_match_locations'
    C_FN = 'fm44_format_match_locations_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.fuzzy_match')
        return mod._format_match_locations(fx.get("content") or "", [tuple(m) for m in (fx.get("matches") or [])], fx.get("cap", 5))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
