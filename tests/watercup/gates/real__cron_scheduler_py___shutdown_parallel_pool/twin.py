"""twin for cron/scheduler.py:_shutdown_parallel_pool."""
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
    PY_FN = "_shutdown_parallel_pool"
    C_FN = "_shutdown_parallel_pool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_pools = dict(getattr(mod, "_parallel_pools", {}) or {})
        saved_workers = dict(getattr(mod, "_parallel_pool_max_workers", {}) or {})
        try:
            if hasattr(mod, "_parallel_pools"):
                mod._parallel_pools.clear()
                mod._parallel_pools["h"] = types.SimpleNamespace(shutdown=lambda wait=True, cancel_futures=False: calls.append((wait, cancel_futures)))
            if hasattr(mod, "_parallel_pool_max_workers"):
                mod._parallel_pool_max_workers.clear()
                mod._parallel_pool_max_workers["h"] = 2
            self._fn()
            return "%d|%d" % (len(calls), len(mod._parallel_pools))
        finally:
            if hasattr(mod, "_parallel_pools"):
                mod._parallel_pools.clear()
                mod._parallel_pools.update(saved_pools)
            if hasattr(mod, "_parallel_pool_max_workers"):
                mod._parallel_pool_max_workers.clear()
                mod._parallel_pool_max_workers.update(saved_workers)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
