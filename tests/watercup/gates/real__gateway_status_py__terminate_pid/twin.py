"""twin for gateway/status.py:terminate_pid."""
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
    PY_FN = "terminate_pid"
    C_FN = "terminate_pid"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os, signal as _sig
        saved_kill = _os.kill
        saved_start = mod._get_process_start_time
        saved_agree = mod._start_times_agree
        saved_win = mod._IS_WINDOWS
        calls = []
        try:
            _os.kill = lambda pid, sig: calls.append((pid, sig))
            mod._get_process_start_time = lambda pid: fx.get("current_start")
            mod._start_times_agree = lambda a, b: bool(fx.get("agree"))
            mod._IS_WINDOWS = False
            try:
                self._fn(int(fx.get("pid") or 4242), force=bool(fx.get("force")), expected_start_time=fx.get("expected") if fx.get("has_expected") else None)
                return "kill:%s:%s" % (calls[0][0], calls[0][1]) if calls else "none"
            except OSError as e:
                return "raise:%s" % type(e).__name__
        finally:
            _os.kill = saved_kill
            mod._get_process_start_time = saved_start
            mod._start_times_agree = saved_agree
            mod._IS_WINDOWS = saved_win

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
