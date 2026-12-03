"""twin for hermes_cli/active_sessions.py:active_session_limit_message."""
import json as _json
from unittest import mock
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/active_sessions.py"
    PY_FN = "active_session_limit_message"
    C_FN = "hermes_cli_active_sessions_active_session_limit_message"

    def call(self, inp, inputs, idx=0):
        obj = _json.loads(inp)
        import hermes_cli.active_sessions as m
        with mock.patch.object(m.time, "time", return_value=float(obj.get("now", 0))):
            return self._fn(obj.get("active", 0), obj.get("max", 0), obj.get("entries") or [])

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
