"""twin for gateway/status.py:get_running_pid."""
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
    PY_FN = "get_running_pid"
    C_FN = "get_running_pid"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("gateway.status_scoped_locks")
        stub.scoped_lock_pid_is_ours = lambda record: True
        saved_mod = sys.modules.get("gateway.status_scoped_locks")
        saved = {k: getattr(mod, k, None) for k in ("is_gateway_runtime_lock_active", "_read_pid_record", "_read_gateway_lock_record", "_live_pid_from_record", "_pid_record_belongs_to_current_profile", "recorded_gateway_home_conflicts", "_record_matches_live_gateway_pid", "_get_pid_path", "_get_gateway_lock_path", "_cleanup_invalid_pid_path")}
        try:
            sys.modules["gateway.status_scoped_locks"] = stub
            mod.is_gateway_runtime_lock_active = lambda p: bool(fx.get("lock_active"))
            mod._get_pid_path = lambda: Path("/x/gateway.pid")
            mod._get_gateway_lock_path = lambda p=None: Path("/x/gateway.lock")
            mod._read_pid_record = lambda p=None: {"pid": fx.get("matched_pid")} if fx.get("matched_pid") else None
            mod._read_gateway_lock_record = lambda p=None: None
            mod._live_pid_from_record = lambda rec: fx.get("matched_pid") if rec else None
            mod._pid_record_belongs_to_current_profile = lambda rec: True
            mod.recorded_gateway_home_conflicts = lambda rec, expected_home=None: False
            mod._record_matches_live_gateway_pid = lambda rec, pid, expected_home=None: True
            mod._cleanup_invalid_pid_path = lambda *a, **kw: None
            r = self._fn()
            return str(r) if r else "none"
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.status_scoped_locks", None)
            else:
                sys.modules["gateway.status_scoped_locks"] = saved_mod
            for k, v in saved.items():
                if v is not None:
                    setattr(mod, k, v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
