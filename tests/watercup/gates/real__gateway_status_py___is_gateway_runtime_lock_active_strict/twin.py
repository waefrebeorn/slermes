"""twin for gateway/status.py:_is_gateway_runtime_lock_active_strict."""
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
    PY_FN = "_is_gateway_runtime_lock_active_strict"
    C_FN = "_is_gateway_runtime_lock_active_strict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        lockp = td / "gateway.lock"
        mode = int(fx.get("mode") or 0)
        if mode == 1:
            lockp.write_text("x")
        saved_probe = mod._probe_lock_file
        try:
            mod._probe_lock_file = lambda handle: bool(fx.get("held"))
            if mode == 2:
                lockp = td / "nope" / "gateway.lock"
            r = self._fn(lockp)
            return "1" if r else "0"
        except RuntimeError:
            return "raise:RuntimeError"
        finally:
            mod._probe_lock_file = saved_probe

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
