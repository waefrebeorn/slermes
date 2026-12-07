"""twin for gateway/status.py:get_running_pid_cached."""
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
    PY_FN = "get_running_pid_cached"
    C_FN = "get_running_pid_cached"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import time as _time
        saved_sig = mod._file_cache_signature
        saved_under = mod.get_running_pid
        saved_time = _time.monotonic
        calls = {"n": 0}
        def _fake_under(*a, **kw):
            calls["n"] += 1
            return fx.get("underlying_pid")
        try:
            mod._file_cache_signature = lambda p: (bool(fx.get("sig_exists")), fx.get("mtime_ns"), fx.get("size"))
            mod.get_running_pid = _fake_under
            mod._gateway_running_pid_cache.clear()
            _time.monotonic = lambda: float(fx.get("now") or 1000.0)
            r1 = self._fn(Path("/x/gateway.pid"))
            r2 = self._fn(Path("/x/gateway.pid"))
            return "%s|%d" % (r1 if r1 else "none", calls["n"])
        finally:
            mod._file_cache_signature = saved_sig
            mod.get_running_pid = saved_under
            _time.monotonic = saved_time
            mod._gateway_running_pid_cache.clear()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
