"""twin for hermes_cli/update_cmd_fleet.py:_restart_macos_launchd_gateways."""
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
    PY_FN = "_restart_macos_launchd_gateways"
    C_FN = "_restart_macos_launchd_gateways"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = {k: sys.modules.get(k) for k in ("hermes_cli.gateway", "hermes_cli.update_cmd_posix_pause", "hermes_cli.update_fleet_scope", "hermes_cli.update_cmd_drain_report")}
            gw = types.ModuleType("hermes_cli.gateway")
            gw.get_launchd_label = lambda: "ai.hermes.gateway"
            gw.get_launchd_plist_path = lambda: Path("/nope.plist")
            gw.launchd_gateway_labels_for_install = lambda: ["ai.hermes.gateway-work"]
            gw.legacy_launchd_labels_for_install = lambda exclude=(): []
            gw._graceful_restart_via_sigusr1 = lambda pid, drain_timeout=None, on_progress=None: True
            gw._launchd_kickstart = lambda label, domain: None
            gw._locate_launchd_gateway_service = lambda label: ("gui/501", 777)
            gw._wait_for_launchd_service_pid = lambda label, old_pid=None, timeout=None, domain=None: True
            pause = types.ModuleType("hermes_cli.update_cmd_posix_pause")
            pause.already_restarted = lambda: {"labels": []}
            pause.is_left_pending = lambda pid: False
            scope = types.ModuleType("hermes_cli.update_fleet_scope")
            scope.launchd_label_skip_notice = lambda label: None
            drain = types.ModuleType("hermes_cli.update_cmd_drain_report")
            drain.drain_progress_reporter = lambda home, budget_s=None: (lambda *a, **k: None)
            orig_restart = mod._restart_launchd_gateway_after_update
            orig_sig = mod._signalled_identity
            orig_pending = mod._restart_left_pending
            orig_home = mod._gateway_home_for_pid
            try:
                sys.modules["hermes_cli.gateway"] = gw
                sys.modules["hermes_cli.update_cmd_posix_pause"] = pause
                sys.modules["hermes_cli.update_fleet_scope"] = scope
                sys.modules["hermes_cli.update_cmd_drain_report"] = drain
                mod._restart_launchd_gateway_after_update = lambda **k: (["ai.hermes.gateway"], [])
                mod._signalled_identity = lambda pid: 111
                mod._restart_left_pending = lambda *a, **k: False
                mod._gateway_home_for_pid = lambda pid: Path("/home-x")
                restarted = []
                failed = []
                mod._restart_macos_launchd_gateways(restarted, failed, 5.0)
                return "%s:%s" % (",".join(restarted), ",".join(failed))
            finally:
                mod._restart_launchd_gateway_after_update = orig_restart
                mod._signalled_identity = orig_sig
                mod._restart_left_pending = orig_pending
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
