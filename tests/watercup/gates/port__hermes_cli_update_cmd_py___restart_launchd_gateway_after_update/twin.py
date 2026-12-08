"""twin for hermes_cli/update_cmd_fleet.py:_restart_launchd_gateway_after_update."""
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
    PY_FN = "_restart_launchd_gateway_after_update"
    C_FN = "_restart_launchd_gateway_after_update"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = {k: sys.modules.get(k) for k in ("hermes_cli.gateway", "hermes_cli.update_fleet_scope")}
            d = Path(tempfile.mkdtemp(prefix="ve-launchd-"))
            plist = d / "ai.hermes.gateway.plist"
            state = {"restart": 999}
            gw = types.ModuleType("hermes_cli.gateway")
            gw.get_launchd_label = lambda: "ai.hermes.gateway"
            gw.get_launchd_plist_path = lambda: plist
            gw.launchd_restart = lambda: state["restart"]
            gw.wait_for_launchd_gateway_supervision = lambda label=None, old_pid=None: True
            gw._is_pid_ancestor_of_current_process = lambda pid: False
            gw._launchctl_supervised_pid = lambda label: 555
            scope = types.ModuleType("hermes_cli.update_fleet_scope")
            scope.launchd_label_skip_notice = lambda label: None
            try:
                sys.modules["hermes_cli.gateway"] = gw
                sys.modules["hermes_cli.update_fleet_scope"] = scope
                a = mod._restart_launchd_gateway_after_update()
                plist.write_text("x", encoding="utf-8")
                pending = set()
                b = mod._restart_launchd_gateway_after_update(self_restart_pending=pending)
                state["restart"] = None
                c = mod._restart_launchd_gateway_after_update()
                return "%s|%s|%s:%s" % (a, b, c, sorted(pending))
            finally:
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
