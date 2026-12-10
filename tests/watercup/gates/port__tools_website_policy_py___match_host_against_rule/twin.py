'''twin for tools/website_policy.py:_match_host_against_rule.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/website_policy.py'
    PY_FN = '_match_host_against_rule'
    C_FN = 'wp47_match_host_against_rule_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import fnmatch as _fm
        _o = _fm.fnmatch
        _fm.fnmatch = lambda h, p: bool(fx.get("fnmatch"))
        try:
            r = mod._match_host_against_rule(fx.get("host") or "", fx.get("pattern") or "")
        finally:
            _fm.fnmatch = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
