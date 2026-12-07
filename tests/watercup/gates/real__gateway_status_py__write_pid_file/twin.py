"""twin for gateway/status.py:write_pid_file."""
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
    PY_FN = "write_pid_file"
    C_FN = "write_pid_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        target = td / "gateway.pid"
        if fx.get("preexists"):
            target.write_text("{}")
        saved_path = mod._get_pid_path
        saved_build = mod._build_pid_record
        saved_clear = mod._clear_running_pid_cache
        try:
            mod._get_pid_path = lambda: target
            mod._build_pid_record = lambda: {"pid": fx.get("pid")}
            mod._clear_running_pid_cache = lambda: None
            try:
                self._fn()
                import json as _json
                rec = _json.loads(target.read_text())
                return "written|%s" % rec.get("pid")
            except FileExistsError:
                return "raise:FileExistsError"
        finally:
            mod._get_pid_path = saved_path
            mod._build_pid_record = saved_build
            mod._clear_running_pid_cache = saved_clear

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
