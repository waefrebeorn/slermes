"""twin for tools/terminal_tool.py:_resolve_notification_flag_conflict."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_resolve_notification_flag_conflict"
    C_FN = "_resolve_notification_flag_conflict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(notify_on_complete=fx.get("notify_on_complete", True), watch_patterns=fx.get("watch_patterns") or ["x"], background=fx.get("background", True))
        return "None|%s" % (r[1][:20] if isinstance(r, tuple) and r[1] else "empty") if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
