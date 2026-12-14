"""twin for hermes_cli/gateway.py:launch_detached_profile_gateway_restart."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "launch_detached_profile_gateway_restart"
    C_FN = "launch_detached_profile_gateway_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_spawn = mod._spawn_gateway_restart_watcher
        saved_args = mod._gateway_run_args_for_profile
        seen = {}
        try:
            # the reference now passes idle_exit=/sessions_only= (and takes argv from
            # _capture_gateway_argv), so pin both seams instead of guessing a live process table
            mod._gateway_run_args_for_profile = lambda profile, *a, **kw: list(fx.get("argv") or [])
            mod._capture_gateway_argv = lambda pid: list(fx.get("argv") or [])
            def _fake_spawn(pid, argv, home=None, **kw):
                seen.update(pid=pid, argv=list(argv))
                return bool(fx.get("spawn_ok"))
            mod._spawn_gateway_restart_watcher = _fake_spawn
            r = self._fn(fx.get("profile") or "work", int(fx.get("old_pid") or 0))
            if not fx.get("old_pid"):
                return "False"
            return "%s|%s" % ("True" if r else "False", " ".join(seen.get("argv") or []))
        finally:
            mod._spawn_gateway_restart_watcher = saved_spawn
            mod._gateway_run_args_for_profile = saved_args

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
