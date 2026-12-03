"""twin for hermes_cli/active_sessions.py:summarize_holders.

The age in the phrase is time.time() - min(started_at); the fixture carries `now` so both sides
measure the same clock. Patching it is the twin's job -- a gate that compared two wall clocks would
be flaky at every minute boundary.
"""
import json as _json
from unittest import mock
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/active_sessions.py"
    PY_FN = "summarize_holders"
    C_FN = "activesess_summarize_holders"

    def call(self, inp, inputs, idx=0):
        obj = _json.loads(inp)
        import hermes_cli.active_sessions as m
        with mock.patch.object(m.time, "time", return_value=float(obj.get("now", 0))):
            return self._fn(obj.get("entries") or [])

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
