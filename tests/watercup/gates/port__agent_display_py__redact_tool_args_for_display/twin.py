"""twin for agent/display.py:redact_tool_args_for_display.

args is a DICT in the reference, so the fixture is a JSON object keyed by parameter name
(the runtime's TwinBase.call binds those). Both sides are then canonicalised to compact
JSON with sorted keys, because the port returns a JSON *string* and Python a dict --
comparing reprs of different shapes would report a shape difference as a value divergence.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/display.py"
    PY_FN = "redact_tool_args_for_display"
    C_FN = "redact_tool_args_for_display"

    def norm(self, c, result):
        c.valstr(_canon(result))


def _canon(v):
    if v is None:
        return "null"
    try:
        return json.dumps(v, sort_keys=True, separators=(",", ":"))
    except (TypeError, ValueError):
        return str(v)


_t = _Twin()
trace = _t.trace
run = _t.run
