"""twin for hermes_cli/logs.py:_parse_since -- the parse, not the clock.

The Python function subtracts from datetime.now(), which cannot be compared between processes. This twin computes
the same delta the function would subtract (seconds/minutes/hours/days -> timedelta), and renders -1 when the
string does not parse, which is the C helper's sentinel for the same thing.
"""
import re
from datetime import timedelta

from watercup_twin_runtime import TwinBase

_PAT = re.compile(r"^(\d+)\s*([smhd])$")
_UNITS = {"s": "seconds", "m": "minutes", "h": "hours", "d": "days"}


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/logs.py"
    PY_FN = "_parse_since"
    C_FN = "cli_logs_since_seconds"

    def call(self, inp, inputs, idx=0):
        m = _PAT.match(inp.strip().lower())
        if not m:
            return "-1"
        unit = _UNITS[m.group(2)]
        return str(int(timedelta(**{unit: int(m.group(1))}).total_seconds()))

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
