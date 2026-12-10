'''twin for tools/schema_sanitizer.py:_rename_property_keys.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/schema_sanitizer.py'
    PY_FN = '_rename_property_keys'
    C_FN = 'ss45_rename_property_keys_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.schema_sanitizer')
        r = mod._rename_property_keys({k: {} for k in (fx.get("props") or [])}, "p")
        return ";".join("%s=%s" % (k, v) for k, v in r.items())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
