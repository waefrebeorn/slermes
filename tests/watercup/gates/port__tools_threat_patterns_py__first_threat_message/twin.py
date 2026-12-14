'''twin for tools/threat_patterns.py:first_threat_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'approval/threat_patterns.py'
    PY_FN = 'first_threat_message'
    C_FN = 'tp45_first_threat_message_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.threat_patterns')
        mod.scan_for_threats = lambda content, scope="strict": fx.get("findings") or []
        r = mod.first_threat_message("x")
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
