"""twin for hermes_cli/service_manager.py:validate_profile_name.

The live function raises ValueError; the C port returns -1 with the message in
err. The twin maps the raise to (-1, message) and cups the same "code:err"
string the C harness builds, so parity compares the rejection text, not an
exception vs an int.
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
            return (0, "")
        except ValueError as e:
            return (-1, str(e))

    def norm(self, c, result):
        c.valstr("%d:%s" % (result[0], result[1]))


_t = _Twin()
trace = _t.trace
run = _t.run
