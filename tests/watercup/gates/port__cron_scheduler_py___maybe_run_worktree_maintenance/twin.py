"""twin for cron/scheduler.py:_maybe_run_worktree_maintenance."""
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
    PY_FN = "_maybe_run_worktree_maintenance"
    C_FN = "_maybe_run_worktree_maintenance"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_constants")
        stub.get_hermes_home = lambda: Path(fx.get("home") or "/home/u/.hermes")
        saved_hc = sys.modules.get("hermes_constants")
        saved_stamps = getattr(mod, "_last_worktree_maintenance_at", None)
        import time as _time
        home_key = fx.get("home") or "/home/u/.hermes"
        try:
            sys.modules["hermes_constants"] = stub
            mod._last_worktree_maintenance_at = {home_key: _time.monotonic()}
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if saved_hc is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_hc
            mod._last_worktree_maintenance_at = saved_stamps

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
