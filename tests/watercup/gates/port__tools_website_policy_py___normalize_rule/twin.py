'''twin for tools/website_policy.py:_normalize_rule.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/website_policy.py'
    PY_FN = '_normalize_rule'
    C_FN = 'wp47_normalize_rule_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        r = mod._normalize_rule(fx.get("rule"))
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
