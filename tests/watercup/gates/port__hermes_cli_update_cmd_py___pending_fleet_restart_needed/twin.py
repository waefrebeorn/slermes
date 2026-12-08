"""twin for hermes_cli/update_cmd_fleet.py:_pending_fleet_restart_needed."""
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
    PY_FN = "_pending_fleet_restart_needed"
    C_FN = "_pending_fleet_restart_needed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            orig_armed = mod._fleet_restart_obligation_armed
            orig_obsolete = mod._marker_only_restart_obsolete
            orig_owed = mod._receipt_owed_gateways
            orig_stale = mod._receipt_reports_stale_runtime
            orig_covers = mod._live_fleet_covers_receipt
            saved_cmd = sys.modules.get("hermes_cli.update_cmd")
            cmd = types.ModuleType("hermes_cli.update_cmd")
            cmd._current_checkout_sha = lambda: "sha1"
            try:
                sys.modules["hermes_cli.update_cmd"] = cmd
                mod._fleet_restart_obligation_armed = lambda: False
                mod._receipt_owed_gateways = lambda receipt, pm: set()
                mod._receipt_reports_stale_runtime = lambda receipt: True
                mod._live_fleet_covers_receipt = lambda sha, receipt, owed: False
                a = mod._pending_fleet_restart_needed(receipt={}, pending_manual=[])
                mod._live_fleet_covers_receipt = lambda sha, receipt, owed: True
                b = mod._pending_fleet_restart_needed(receipt={}, pending_manual=[])
                mod._fleet_restart_obligation_armed = lambda: True
                mod._marker_only_restart_obsolete = lambda: False
                c = mod._pending_fleet_restart_needed(receipt={}, pending_manual=[])
                return "%s:%s:%s" % (a, b, c)
            finally:
                mod._fleet_restart_obligation_armed = orig_armed
                mod._marker_only_restart_obsolete = orig_obsolete
                mod._receipt_owed_gateways = orig_owed
                mod._receipt_reports_stale_runtime = orig_stale
                mod._live_fleet_covers_receipt = orig_covers
                if saved_cmd is None:
                    sys.modules.pop("hermes_cli.update_cmd", None)
                else:
                    sys.modules["hermes_cli.update_cmd"] = saved_cmd
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
