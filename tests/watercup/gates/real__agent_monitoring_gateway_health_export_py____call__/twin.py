"""twin for agent/monitoring/gateway_health_export.py:__call__."""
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
    PY_FN = "GatewayDiagnosticLogStreamer.__call__"
    C_FN = "__call__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Streamer = vars(mod).get("GatewayDiagnosticLogStreamer")
            obj = object.__new__(Streamer)
            records = []
            class _LogRecord:
                def __init__(self, **kw):
                    self.kw = kw
                    records.append(self)
            class _Logger:
                def __init__(self, tag):
                    self.tag = tag
                def emit(self, record):
                    records.append((self.tag, record))
            obj._sdk = {
                "LogRecord": _LogRecord,
                "INVALID_TRACE_ID": "tid0",
                "INVALID_SPAN_ID": "sid0",
                "TraceFlags": types.SimpleNamespace(DEFAULT="flags"),
                "SeverityNumber": types.SimpleNamespace(WARN="w", ERROR="e", INFO="i", DEBUG="d", FATAL="f"),
            }
            obj._provider = types.SimpleNamespace(get_logger=lambda name=None: _Logger(name))
            obj._logger = _Logger("default")
            obj.exported = 0
            obj([{"event": "gateway_diagnostic", "severity": "error", "ts_ns": 123, "source_logger": "gateway.run"}, {"event": "other"}, {"event": "gateway_diagnostic", "severity": "info"}])
            sev = [r.kw.get("severity_text") for r in records if hasattr(r, "kw")]
            return "%d:%s" % (obj.exported, ",".join(str(s) for s in sev))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
