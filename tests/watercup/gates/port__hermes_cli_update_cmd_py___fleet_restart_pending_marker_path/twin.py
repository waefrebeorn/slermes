"""twin for hermes_cli/update_cmd_fleet.py:_fleet_restart_pending_marker_path."""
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
    PY_FN = "_fleet_restart_pending_marker_path"
    C_FN = "_fleet_restart_pending_marker_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-marker-"))
            saved = sys.modules.get("hermes_cli.update_cmd")
            fake = types.ModuleType("hermes_cli.update_cmd")
            fake.get_hermes_home = lambda: d
            try:
                sys.modules["hermes_cli.update_cmd"] = fake
                p = mod._fleet_restart_pending_marker_path()
                return "%s:%s" % (p.parent == d, p.name == vars(mod)["_FLEET_RESTART_PENDING_NAME"])
            finally:
                if saved is None:
                    sys.modules.pop("hermes_cli.update_cmd", None)
                else:
                    sys.modules["hermes_cli.update_cmd"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
