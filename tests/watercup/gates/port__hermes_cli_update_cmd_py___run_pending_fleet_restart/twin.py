"""twin for hermes_cli/update_cmd_fleet.py:_run_pending_fleet_restart."""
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
    PY_FN = "_run_pending_fleet_restart"
    C_FN = "_run_pending_fleet_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("hermes_cli._old_updater")
            seen = []
            fake = types.ModuleType("hermes_cli._old_updater")
            fake.stop_for_relaunch = lambda incomplete=False: seen.append(incomplete)
            try:
                sys.modules["hermes_cli._old_updater"] = fake
                r = mod._run_pending_fleet_restart()
                return "%s:%s" % (r is None, seen)
            finally:
                if saved is None:
                    sys.modules.pop("hermes_cli._old_updater", None)
                else:
                    sys.modules["hermes_cli._old_updater"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
