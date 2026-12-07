"""twin for hermes_cli/gateway.py:_prepare_profile_gateway_update_restart."""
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
    PY_FN = "_prepare_profile_gateway_update_restart"
    C_FN = "_prepare_profile_gateway_update_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cap = mod._capture_gateway_argv
        saved_det = mod.launch_detached_profile_gateway_restart
        saved_cmd = mod.launch_detached_gateway_restart_by_cmdline
        try:
            mod._capture_gateway_argv = lambda pid: list(fx.get("argv") or []) or None
            mod.launch_detached_profile_gateway_restart = lambda profile, pid: bool(fx.get("detached_ok"))
            mod.launch_detached_gateway_restart_by_cmdline = lambda pid, argv: bool(fx.get("cmdline_ok"))
            r = self._fn(fx.get("profile") or "work", int(fx.get("pid") or 4242))
            return r if r else "none"
        finally:
            mod._capture_gateway_argv = saved_cap
            mod.launch_detached_profile_gateway_restart = saved_det
            mod.launch_detached_gateway_restart_by_cmdline = saved_cmd

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
