"""twin for gateway/run.py:_update_runtime_status."""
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
    PY_FN = "_update_runtime_status"
    C_FN = "gw_update_status_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        cap = {}
        saved = mod._write_runtime_status_quiet
        def _rec(**kw):
            cap.update(kw)
        R = object.__new__(mod.GatewayRunner)
        R._startup_cleanup_only = bool(fx.get("cleanup"))
        R._restart_requested = bool(fx.get("restart"))
        R._active_work_count = lambda: fx.get("count") or 0
        R._describe_active_work = lambda: fx.get("work") or ""
        try:
            mod._write_runtime_status_quiet = _rec
            R._update_runtime_status(fx.get("state"), fx.get("reason"))
            if not cap:
                return "skipped"
            return "%s|%s|%d|%d|%s" % (cap.get("gateway_state") or "none", cap.get("exit_reason") or "none", 1 if cap.get("restart_requested") else 0, cap.get("active_agents") or 0, cap.get("active_work") or "none")
        finally:
            mod._write_runtime_status_quiet = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
