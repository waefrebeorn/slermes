"""twin for agent/monitoring/gateway_health_export.py:shutdown."""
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
    PY_FN = "shutdown"
    C_FN = "shutdown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import threading as _th
            mod = self._mod
            Runtime = vars(mod).get("GatewayHealthExportRuntime")
            obj = object.__new__(Runtime)
            seen = []
            obj.stop_event = _th.Event()
            obj.thread = types.SimpleNamespace(join=lambda timeout=None: seen.append("joined"))
            obj.log_handler = object()
            obj.streamer = None
            obj.log_streamer = None
            obj.metric_provider = None
            ev = obj.stop_event
            obj.shutdown()
            return "%s:%s:%s" % (ev.is_set(), seen, obj.thread is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
