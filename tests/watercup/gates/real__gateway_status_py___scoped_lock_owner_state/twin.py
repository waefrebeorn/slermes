"""twin for gateway/status.py:_scoped_lock_owner_state."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_scoped_lock_owner_state"
    C_FN = "_scoped_lock_owner_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_e = mod._pid_exists
        saved_s = mod._get_process_start_time
        try:
            mod._pid_exists = lambda pid: bool(fx.get("pid_exists"))
            mod._get_process_start_time = lambda pid: fx.get("live_start") if fx.get("live_known") else None
            return self._fn(int(fx.get("owner_pid") or 4242), int(fx.get("owner_start") or 111))
        finally:
            mod._pid_exists = saved_e
            mod._get_process_start_time = saved_s

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
