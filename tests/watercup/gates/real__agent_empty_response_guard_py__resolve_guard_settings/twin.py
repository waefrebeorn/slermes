"""twin for agent/empty_response_guard.py:resolve_guard_settings.

LIVE returns (bool, Decimal); the cup renders both so a right `enabled` cannot mask a wrong threshold.
Non-dict sections take the schema defaults -- that fixture is a JSON string, not an object.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/empty_response_guard.py"
    PY_FN = "resolve_guard_settings"

    def call(self, inp, inputs, idx=0):
        return self._fn(json.loads(inp))

    def norm(self, c, result):
        en, th = result
        c.valstr("en=%d;th=%.10g" % (1 if en else 0, float(th)))


_t = _Twin()
trace = _t.trace
run = _t.run
