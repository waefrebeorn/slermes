"""twin for hermes_cli/update_cmd_fleet.py:_surviving_gateway_pids_after_failed_restart."""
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
    PY_FN = "_surviving_gateway_pids_after_failed_restart"
    C_FN = "_surviving_gateway_pids_after_failed_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("hermes_cli.gateway")
            fake = types.ModuleType("hermes_cli.gateway")
            fake.find_gateway_pids = lambda all_profiles=False: [111, 222]
            orig_scoped = mod._scoped_manual_gateway_pids
            try:
                sys.modules["hermes_cli.gateway"] = fake
                mod._scoped_manual_gateway_pids = lambda pids, quiet=False: [p for p in pids if p != 222]
                r = mod._surviving_gateway_pids_after_failed_restart()
                return "%s" % (r,)
            finally:
                mod._scoped_manual_gateway_pids = orig_scoped
                if saved is None:
                    sys.modules.pop("hermes_cli.gateway", None)
                else:
                    sys.modules["hermes_cli.gateway"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
