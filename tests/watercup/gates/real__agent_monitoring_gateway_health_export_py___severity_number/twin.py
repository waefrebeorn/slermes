"""twin for agent/monitoring/gateway_health_export.py:_severity_number."""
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
    PY_FN = "_severity_number"
    C_FN = "_severity_number"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            sdk = {"SeverityNumber": types.SimpleNamespace(WARN="w", ERROR="e", INFO="i", DEBUG="d", FATAL="f")}
            f = mod._severity_number
            return "%s|%s|%s|%s" % (f(sdk, "error"), f(sdk, "critical"), f(sdk, None), f(sdk, "bogus"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
