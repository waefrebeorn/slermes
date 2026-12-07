"""twin for gateway/status.py:_wait_for_scoped_lock_owner_exit."""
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
    PY_FN = "_wait_for_scoped_lock_owner_exit"
    C_FN = "_wait_for_scoped_lock_owner_exit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import time as _time
        seq = list(fx.get("states") or [])
        saved_state = mod._scoped_lock_owner_state
        saved_sleep = _time.sleep
        calls = {"sleep": 0}
        try:
            mod._scoped_lock_owner_state = lambda pid, st: seq.pop(0) if seq else "same"
            _time.sleep = lambda s: calls.__setitem__("sleep", calls["sleep"] + 1)
            r = self._fn(int(fx.get("owner_pid") or 4242), int(fx.get("owner_start") or 111), attempts=int(fx.get("attempts") or 3), delay=0.1)
            return "%s|%s" % (r[0], r[1])
        finally:
            mod._scoped_lock_owner_state = saved_state
            _time.sleep = saved_sleep

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
