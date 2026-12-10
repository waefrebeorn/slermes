'''twin for tools/fuzzy_match.py:format_no_match_hint.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/fuzzy_match.py'
    PY_FN = 'format_no_match_hint'
    C_FN = 'fm44_format_no_match_hint_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.fuzzy_match')
        mod.find_closest_lines = lambda a, b: fx.get("hint")
        return mod.format_no_match_hint(fx.get("error"), fx.get("match_count") or 0, fx.get("old_string") or "", fx.get("content") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
