'''twin for tools/fuzzy_match.py:_apply_replacements.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/fuzzy_match.py'
    PY_FN = '_apply_replacements'
    C_FN = 'fm44_apply_replacements_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.fuzzy_match')
        mod._preserve_unicode_in_replacement = lambda region, adj, plan: adj + "{P}"
        mod._reindent_replacement = lambda region, old, adj, match_starts_mid_line=False: adj + "{R}"
        plan = (fx.get("norm_text") or "", []) if fx.get("has_plan") else None
        return mod._apply_replacements(fx.get("content") or "", [tuple(m) for m in (fx.get("matches") or [])], fx.get("new_string") or "", fx.get("old_string"), plan)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
