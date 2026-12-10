'''twin for tools/fuzzy_match.py:is_already_applied.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/fuzzy_match.py'
    PY_FN = 'is_already_applied'
    C_FN = 'fm44_is_already_applied_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.fuzzy_match')
        r = mod.is_already_applied(fx.get("content") or "", fx.get("old_string") or "", fx.get("new_string") or "")
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
