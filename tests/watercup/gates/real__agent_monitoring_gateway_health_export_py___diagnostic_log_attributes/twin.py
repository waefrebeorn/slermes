"""twin for agent/monitoring/gateway_health_export.py:_diagnostic_log_attributes."""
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
    PY_FN = "_diagnostic_log_attributes"
    C_FN = "_diagnostic_log_attributes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            ev = {"event": "gateway_diagnostic", "severity": "error", "profile": "secret-prof", "install_id": "x", "source_logger": "gw", "custom": "drop"}
            out = mod._diagnostic_log_attributes(ev)
            return "%s:%s" % (",".join(sorted(out.keys())), out.get("severity"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
