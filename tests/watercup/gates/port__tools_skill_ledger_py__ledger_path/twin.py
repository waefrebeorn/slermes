'''twin for tools/skill_ledger.py:ledger_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_ledger.py'
    PY_FN = 'ledger_path'
    C_FN = 'sl45_ledger_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.skill_ledger')
        from pathlib import Path as _P
        mod._skills_dir = lambda: _P(fx.get("skills_dir") or "")
        r = mod.ledger_path()
        return str(r).replace("/", chr(92))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
