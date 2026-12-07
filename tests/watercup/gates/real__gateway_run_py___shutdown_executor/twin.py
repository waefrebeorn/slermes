"""twin for gateway/run.py:_shutdown_executor."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_shutdown_executor"
    C_FN = "gw_shutdown_count_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import threading as _th
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        class _W:
            def __init__(self, alive):
                self._alive = alive
            def join(self, timeout=None):
                pass
            def is_alive(self):
                return self._alive
        class _Pool:
            def __init__(self, workers):
                self._workers = workers
        R._executor_lock = _th.Lock()
        R._executor = _Pool([_W(bool(w.get("alive"))) for w in (fx.get("workers") or [])])
        R._housekeeping_executor = None
        saved_stop = mod.GatewayRunner._stop_pool
        try:
            mod.GatewayRunner._stop_pool = staticmethod(lambda ex: list(ex._workers) if ex is not None else [])
            return "%d" % R._shutdown_executor(0.0)
        finally:
            mod.GatewayRunner._stop_pool = saved_stop

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
