"""twin for agent/monitoring/gateway_health_export.py:_profile."""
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
    PY_MODULE = "agent/monitoring/gateway_health_export.py"
    PY_FN = "_profile"
    C_FN = "_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("hermes_cli.profiles")
            fake = types.ModuleType("hermes_cli.profiles")
            fake.get_active_profile_name = lambda: "workprof"
            try:
                sys.modules["hermes_cli.profiles"] = fake
                a = mod._profile()
                def _boom():
                    raise RuntimeError("no profiles")
                fake.get_active_profile_name = _boom
                b = mod._profile()
                return "%s:%s" % (a, b)
            finally:
                if saved is None:
                    sys.modules.pop("hermes_cli.profiles", None)
                else:
                    sys.modules["hermes_cli.profiles"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
