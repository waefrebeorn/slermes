"""twin for cron/scheduler.py:_get_parallel_pool."""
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
    PY_FN = "_get_parallel_pool"
    C_FN = "_get_parallel_pool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("hermes_home_key", "_remember_inflight_home", "_get_hermes_home")}
        saved_pools = dict(getattr(mod, "_parallel_pools", {}) or {})
        saved_workers = dict(getattr(mod, "_parallel_pool_max_workers", {}) or {})
        pool = None
        try:
            if saved.get("hermes_home_key") is not None:
                mod.hermes_home_key = lambda p: "hk1"
            if saved.get("_remember_inflight_home") is not None:
                mod._remember_inflight_home = lambda p: p
            if saved.get("_get_hermes_home") is not None:
                mod._get_hermes_home = lambda: Path("/home/u/.hermes")
            if hasattr(mod, "_parallel_pools"):
                mod._parallel_pools.clear()
            if hasattr(mod, "_parallel_pool_max_workers"):
                mod._parallel_pool_max_workers.clear()
            pool = self._fn(int(fx.get("max_workers") or 2))
            return str(pool._max_workers)
        finally:
            if pool is not None:
                pool.shutdown(wait=False)
            if hasattr(mod, "_parallel_pools"):
                mod._parallel_pools.clear()
                mod._parallel_pools.update(saved_pools)
            if hasattr(mod, "_parallel_pool_max_workers"):
                mod._parallel_pool_max_workers.clear()
                mod._parallel_pool_max_workers.update(saved_workers)
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
