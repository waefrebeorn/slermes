"""twin for hermes_cli/update_cmd_fleet.py:_fleet_probe_expected_runtimes."""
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
    PY_FN = "_fleet_probe_expected_runtimes"
    C_FN = "_fleet_probe_expected_runtimes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._fleet_probe_expected_runtimes
            plan_gw = types.SimpleNamespace(runtimes=[types.SimpleNamespace(kind="gateway")])
            plan_serve = types.SimpleNamespace(runtimes=[types.SimpleNamespace(kind="serve")])
            a = f(None, [], "tok", [], [])
            b = f(plan_gw, [], None, [], [])
            c = f(plan_serve, [], None, [], [])
            e = f(None, [123], None, [], [])
            g = f(None, [], None, ["svc"], [])
            return "%s:%s:%s:%s:%s" % (a, b, c, e, g)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
