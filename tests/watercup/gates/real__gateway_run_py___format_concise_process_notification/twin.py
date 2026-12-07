"""twin for gateway/run.py:_format_concise_process_notification."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_format_concise_process_notification"
    C_FN = "gw_concise_notify_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return self._fn(fx.get("session_id") or "", fx.get("command") or "", fx.get("exit_code"), fx.get("output") or "", fx.get("duration"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
