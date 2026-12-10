'''twin for tools/skills_guard.py:_unicode_char_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skills_guard.py'
    PY_FN = '_unicode_char_name'
    C_FN = 'sg45_unicode_char_name_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(bytes.fromhex(_json.loads(inp)["fx_hex"]).decode("utf-8"))
        mod = _sys.modules.get('tools.skills_guard')
        mod._INVISIBLE_CHAR_NAMES = fx.get("names") or {}
        return mod._unicode_char_name((fx.get("char") or "")[0] if fx.get("char") else "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
