"""twin for cron/scheduler.py:_reclaim_fds_best_effort."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_reclaim_fds_best_effort"
    C_FN = "_reclaim_fds_best_effort"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("gc")
        calls = []
        stub.collect = lambda: calls.append("gc") or 0
        saved_gc = sys.modules.get("gc")
        fn_names = [n for n in ("apply_nofile_soft_limit",) if hasattr(self._mod, n)]
        saved_applied = {n: getattr(self._mod, n) for n in fn_names}
        try:
            sys.modules["gc"] = stub
            for _n in fn_names:
                setattr(self._mod, _n, lambda *a, **kw: calls.append("nofile"))
            self._fn()
            return "reclaimed" if calls else "noop"
        finally:
            if saved_gc is None:
                sys.modules.pop("gc", None)
            else:
                sys.modules["gc"] = saved_gc
            for _n, _v in saved_applied.items():
                setattr(self._mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
