"""twin for hermes_cli/service_manager.py:validate_profile_name (canonical; port__ gate is superseded by this one).

The live raises ValueError on an invalid profile; the C returns -1 + message.
The twin returns the cup string directly so the runner applies it.
"""
import os
import sys

from watercup_twin_runtime import TwinBase

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
_NS = None



def _load():
    global _NS
    if _NS is None:
        if QUARRY not in sys.path:
            sys.path.insert(0, QUARRY)
        from hermes_cli import service_manager as m
        _NS = m
    return _NS



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/service_manager.py"
    PY_FN = "validate_profile_name"
    C_FN = "sm_validate_profile_name"

    def call(self, inp, inputs, idx=0):
        try:
            _load().validate_profile_name(inp)
            return "0:"
        except ValueError as e:
            return "-1:%s" % e

    def norm(self, c, result):
        c.valstr(result)



_t = _Twin()
trace = _t.trace
run = _t.run
