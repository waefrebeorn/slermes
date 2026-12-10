'''twin for tools/fuzzy_match.py:_unicode_normalize.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/fuzzy_match.py'
    PY_FN = '_unicode_normalize'
    C_FN = 'fm44_unicode_normalize_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(bytes.fromhex(_json.loads(inp)["fx_hex"]).decode("utf-8"))
        mod = _sys.modules.get('tools.fuzzy_match')
        mod.UNICODE_MAP = fx.get("map") or {}
        return mod._unicode_normalize(fx.get("text") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
