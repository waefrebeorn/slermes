"""twin for gateway/status.py:planned_stop_marker_targets_self."""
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
    PY_FN = "planned_stop_marker_targets_self"
    C_FN = "planned_stop_marker_targets_self"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_read = mod._read_live_pid_marker
        saved_names = mod._pid_marker_names_self
        saved_path = mod._get_planned_stop_marker_path
        try:
            mod._get_planned_stop_marker_path = lambda: Path("/x/.gateway-planned-stop.json")
            parsed = ({"target_pid": 4242}, 4242, 111) if fx.get("parsed") else None
            mod._read_live_pid_marker = lambda path, ttl_s: parsed
            mod._pid_marker_names_self = lambda pid, st: bool(fx.get("names_self"))
            return str(self._fn())
        finally:
            mod._read_live_pid_marker = saved_read
            mod._pid_marker_names_self = saved_names
            mod._get_planned_stop_marker_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
