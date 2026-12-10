'''twin for hermes_cli/security_audit.py:_osv_severity_from_record.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/security_audit.py"
    PY_FN = "_osv_severity_from_record"
    C_FN = "sau36_osv_severity_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.security_audit")
        return mod._osv_severity_from_record(fx)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
