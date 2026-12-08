"""twin for agent/monitoring/gateway_health_export.py:_version."""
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
    PY_FN = "_version"
    C_FN = "_version"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("hermes_cli.version_info")
            fake = types.ModuleType("hermes_cli.version_info")
            fake.get_version_info = lambda: types.SimpleNamespace(base_version="9.9.9")
            try:
                sys.modules["hermes_cli.version_info"] = fake
                a = mod._version()
                def _boom():
                    raise RuntimeError("no version")
                fake.get_version_info = _boom
                b = mod._version()
                return "%s:%s" % (a, b)
            finally:
                if saved is None:
                    sys.modules.pop("hermes_cli.version_info", None)
                else:
                    sys.modules["hermes_cli.version_info"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
