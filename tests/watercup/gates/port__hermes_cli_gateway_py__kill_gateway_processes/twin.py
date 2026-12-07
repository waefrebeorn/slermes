"""twin for hermes_cli/gateway.py:kill_gateway_processes."""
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
    PY_FN = "kill_gateway_processes"
    C_FN = "kill_gateway_processes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("gateway.status")
        stub.get_process_start_time = lambda pid: 111.0
        stub.partition_gateway_pids_by_scope = lambda pids: (list(pids), [])
        saved_mod = sys.modules.get("gateway.status")
        saved_find = mod.find_gateway_pids
        saved_term = mod.terminate_pid
        saved_cap = mod._capture_gateway_argv
        calls = []
        try:
            sys.modules["gateway.status"] = stub
            mod.find_gateway_pids = lambda exclude_pids=None, all_profiles=False: list(fx.get("pids") or [])
            mod._capture_gateway_argv = lambda pid: ["gateway", "run"]
            mod.terminate_pid = lambda pid, force=False, expected_start_time=None: calls.append("%s:%s" % (pid, "1" if force else "0"))
            r = self._fn(force=bool(fx.get("force")))
            return "%s|killed:%s" % (",".join(calls), r)
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_mod
            mod.find_gateway_pids = saved_find
            mod.terminate_pid = saved_term
            mod._capture_gateway_argv = saved_cap

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
