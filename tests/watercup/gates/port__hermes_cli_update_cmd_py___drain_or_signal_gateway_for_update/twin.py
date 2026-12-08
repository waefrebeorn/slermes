"""twin for hermes_cli/update_cmd_fleet.py:_drain_or_signal_gateway_for_update."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_fleet.py"
    PY_FN = "_drain_or_signal_gateway_for_update"
    C_FN = "_drain_or_signal_gateway_for_update"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = {k: sys.modules.get(k) for k in ("hermes_cli.gateway", "hermes_cli.update_fleet_scope", "hermes_cli.update_cmd_posix_pause", "hermes_cli.update_cmd_drain_report")}
            gw = types.ModuleType("hermes_cli.gateway")
            gw.GATEWAY_LOOP_WEDGED = "wedged"
            seen = []
            gw._escalate_wedged_gateway = lambda pid: seen.append(("escalate", pid))
            gw._graceful_restart_via_sigusr1 = lambda pid, drain_timeout=None, on_progress=None: True
            gw._is_pid_ancestor_of_current_process = lambda pid: pid == 111
            gw._request_gateway_self_restart = lambda pid: True
            gw.probe_gateway_loop_liveness = lambda pid: "wedged" if pid == 222 else "live"
            scope = types.ModuleType("hermes_cli.update_fleet_scope")
            scope.gateway_pid_foreign_checkout = lambda pid: None
            scope.announce_skipped_runtime = lambda *a, **k: seen.append(("announce", a))
            pause = types.ModuleType("hermes_cli.update_cmd_posix_pause")
            pause.is_left_pending = lambda pid: pid == 444
            drain = types.ModuleType("hermes_cli.update_cmd_drain_report")
            drain.drain_progress_reporter = lambda home, budget_s=None: (lambda *a, **k: None)
            orig_home = mod._gateway_home_for_pid
            try:
                sys.modules["hermes_cli.gateway"] = gw
                sys.modules["hermes_cli.update_fleet_scope"] = scope
                sys.modules["hermes_cli.update_cmd_posix_pause"] = pause
                sys.modules["hermes_cli.update_cmd_drain_report"] = drain
                mod._gateway_home_for_pid = lambda pid: Path("/home-x")
                pending = set()
                a = mod._drain_or_signal_gateway_for_update(111, 5.0, "lbl", self_restart_pending=pending)
                b = mod._drain_or_signal_gateway_for_update(222, 5.0, "lbl")
                c = mod._drain_or_signal_gateway_for_update(333, 5.0, "lbl")
                e = mod._drain_or_signal_gateway_for_update(444, 5.0, "lbl")
                return "%s:%s:%s:%s:%s:%s" % (a, pending == {111}, b, c, e, seen)
            finally:
                mod._gateway_home_for_pid = orig_home
                for _k, _v in saved.items():
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
