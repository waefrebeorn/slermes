"""twin for hermes_cli/update_cmd_fleet.py:_clear_fleet_restart_pending_marker."""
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
    PY_FN = "_clear_fleet_restart_pending_marker"
    C_FN = "_clear_fleet_restart_pending_marker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-clearm-"))
            seen = []
            saved_cmd = sys.modules.get("hermes_cli.update_cmd")
            saved_obl = sys.modules.get("hermes_cli.update_host_obligation")
            cmd = types.ModuleType("hermes_cli.update_cmd")
            cmd.get_hermes_home = lambda: d
            cmd._m = lambda: types.SimpleNamespace(_clear_marker_file=lambda p, label=None: seen.append(label))
            obl = types.ModuleType("hermes_cli.update_host_obligation")
            obl.clear_host_obligation = lambda: seen.append("host-cleared")
            try:
                sys.modules["hermes_cli.update_cmd"] = cmd
                sys.modules["hermes_cli.update_host_obligation"] = obl
                mod._clear_fleet_restart_pending_marker()
                return "%s" % (seen,)
            finally:
                for _k, _v in (("hermes_cli.update_cmd", saved_cmd), ("hermes_cli.update_host_obligation", saved_obl)):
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
