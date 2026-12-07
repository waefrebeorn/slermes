"""twin for gateway/status.py:get_running_pid_identity_strict."""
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
    PY_FN = "get_running_pid_identity_strict"
    C_FN = "get_running_pid_identity_strict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        pidp = td / "gateway.pid"
        lockp = td / "gateway.lock"
        pidp.write_text("{}")
        if fx.get("lock_exists"):
            lockp.write_text("{}")
        saved_strict = mod._strict_path_exists
        saved_active = mod._is_gateway_runtime_lock_active_strict
        try:
            mod._strict_path_exists = lambda p, label: p.exists()
            mod._is_gateway_runtime_lock_active_strict = lambda p: bool(fx.get("lock_active"))
            r = self._fn(pidp)
            if r is None:
                return "none" if not fx.get("lock_exists") else "none"
            return "%s|%s" % (r[0], r[1])
        finally:
            mod._strict_path_exists = saved_strict
            mod._is_gateway_runtime_lock_active_strict = saved_active

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
