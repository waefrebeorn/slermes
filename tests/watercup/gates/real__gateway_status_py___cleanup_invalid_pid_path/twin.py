"""twin for gateway/status.py:_cleanup_invalid_pid_path."""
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
    PY_FN = "_cleanup_invalid_pid_path"
    C_FN = "_cleanup_invalid_pid_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        p = td / "gateway.pid"
        p.write_text("4242")
        calls = {"clear": 0}
        saved = mod._clear_running_pid_cache
        try:
            mod._clear_running_pid_cache = lambda: calls.__setitem__("clear", calls["clear"] + 1)
            self._fn(p, cleanup_stale=bool(fx.get("cleanup_stale")))
            return "%s|%d" % ("0" if p.exists() else "1", calls["clear"])
        finally:
            mod._clear_running_pid_cache = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
