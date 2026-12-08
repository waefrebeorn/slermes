"""twin for tools/environments/vercel_sandbox.py:_ensure_vercel_sdk."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/environments/vercel_sandbox.py"
    PY_FN = "_ensure_vercel_sdk"
    C_FN = "_ensure_vercel_sdk"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            os.environ.pop("VERCEL_TELEMETRY_DISABLED", None)
            calls = []
            fake_pm = types.ModuleType("pm")
            fake_pm.ensure_import = lambda name: calls.append(name)
            saved_pm = sys.modules.get("pm")
            sys.modules["pm"] = fake_pm
            try:
                mod._ensure_vercel_sdk()
                return "%s:%s" % (os.environ.get("VERCEL_TELEMETRY_DISABLED"), calls[0] if calls else "-")
            finally:
                if saved_pm is None:
                    sys.modules.pop("pm", None)
                else:
                    sys.modules["pm"] = saved_pm
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
