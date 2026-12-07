"""twin for gateway/status.py:remove_pid_file."""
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
    PY_FN = "remove_pid_file"
    C_FN = "remove_pid_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile, os as _os
        td = Path(tempfile.mkdtemp())
        p = td / "gateway.pid"
        p.write_text(json.dumps({"pid": fx.get("file_pid")}))
        saved_path = mod._get_pid_path
        saved_getpid = _os.getpid
        saved_clear = mod._clear_running_pid_cache
        try:
            mod._get_pid_path = lambda: p
            _os.getpid = lambda: int(fx.get("self_pid") or 4242)
            mod._clear_running_pid_cache = lambda: None
            self._fn()
            return "kept" if p.exists() else "removed"
        finally:
            mod._get_pid_path = saved_path
            _os.getpid = saved_getpid
            mod._clear_running_pid_cache = saved_clear

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
