"""twin for gateway/status.py:write_planned_stop_marker."""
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
    PY_FN = "write_planned_stop_marker"
    C_FN = "write_planned_stop_marker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile, os as _os, json as _json
        td = Path(tempfile.mkdtemp())
        marker = td / ".gateway-planned-stop.json"
        saved_path = mod._get_planned_stop_marker_path
        saved_start = mod._get_process_start_time
        saved_utc = mod._utc_now_iso
        saved_getpid = _os.getpid
        try:
            mod._get_planned_stop_marker_path = lambda: marker
            mod._get_process_start_time = lambda pid: fx.get("start_time")
            mod._utc_now_iso = lambda: "2026-01-02T03:04:05+00:00"
            _os.getpid = lambda: int(fx.get("stopper_pid") or 9999)
            r = self._fn(int(fx.get("target_pid") or 4242))
            rec = _json.loads(marker.read_text()) if marker.exists() else {}
            return "%s|%s|%s|%s" % (r, rec.get("target_pid"), rec.get("target_start_time"), rec.get("stopper_pid"))
        finally:
            mod._get_planned_stop_marker_path = saved_path
            mod._get_process_start_time = saved_start
            mod._utc_now_iso = saved_utc
            _os.getpid = saved_getpid

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
