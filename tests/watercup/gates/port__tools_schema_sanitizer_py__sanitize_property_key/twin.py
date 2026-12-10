'''twin for tools/schema_sanitizer.py:sanitize_property_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/schema_sanitizer.py'
    PY_FN = 'sanitize_property_key'
    C_FN = 'ss45_sanitize_property_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.schema_sanitizer')
        return mod.sanitize_property_key(fx.get("key") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
