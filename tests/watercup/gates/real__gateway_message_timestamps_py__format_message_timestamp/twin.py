"""twin for gateway/message_timestamps.py::format_message_timestamp.

The generic walker fills EVERY positional parameter from the walk, so the second fixture landed in
`tz` (a tzinfo) -- "tzinfo argument must be None or of a tzinfo subclass, not type 'str'" -- and
dt.replace(tzinfo=tz) raised TypeError that _localize/parse swallowed into None. Either way the Python
cup was an ERROR or a wrong "". The reference call made by the C harness is format_message_timestamp(text)
with the default tz=None (the local zone).
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/message_timestamps.py"
    PY_FN = "format_message_timestamp"
    C_FN = "mts_format_message_timestamp"

    def call(self, inp, inputs, idx=0):
        return self._fn("" if inp is None else str(inp))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
