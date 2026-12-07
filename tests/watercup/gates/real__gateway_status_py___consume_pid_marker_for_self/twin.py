"""twin for gateway/status.py:_consume_pid_marker_for_self."""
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
    PY_FN = "_consume_pid_marker_for_self"
    C_FN = "_consume_pid_marker_for_self"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        marker = td / ".gateway-takeover.json"
        marker.write_text("{}")
        saved = (mod._read_live_pid_marker, mod._get_process_hermes_home, mod._same_hermes_home, mod._pid_marker_names_self, mod._unlink_quietly)
        calls = []
        parsed = None
        if fx.get("parsed"):
            parsed = ({"target_hermes_home": fx.get("record_home")}, int(fx.get("pid") or 4242), fx.get("start_time"))
        try:
            mod._read_live_pid_marker = lambda path, ttl_s: parsed
            mod._get_process_hermes_home = lambda: Path(fx.get("current_home") or "/home/u/.hermes")
            mod._same_hermes_home = lambda a, b: str(a) == str(b)
            mod._pid_marker_names_self = lambda pid, st: bool(fx.get("matches"))
            mod._unlink_quietly = lambda p: (calls.append("unlink"), p.unlink(missing_ok=True))
            r = self._fn(marker, ttl_s=60, on_consume=lambda p, rec: calls.append("consume"))
            return "%s|%s" % (r, ",".join(calls) or "none")
        finally:
            mod._read_live_pid_marker, mod._get_process_hermes_home, mod._same_hermes_home, mod._pid_marker_names_self, mod._unlink_quietly = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
