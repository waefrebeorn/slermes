'''twin for tools/website_policy.py:_extract_host_from_urlish.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/website_policy.py'
    PY_FN = '_extract_host_from_urlish'
    C_FN = 'wp47_extract_host_from_urlish_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        return mod._extract_host_from_urlish(fx.get("url") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
