'''twin for tools/skill_ledger.py:ledger_enabled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_ledger.py'
    PY_FN = 'ledger_enabled'
    C_FN = 'sl45_ledger_enabled_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.skill_ledger')
        mod._skills_cfg = lambda k, d: fx.get("cfg") if fx.get("has_cfg") else d
        r = mod.ledger_enabled()
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
