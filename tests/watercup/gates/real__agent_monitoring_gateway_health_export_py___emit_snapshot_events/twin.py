"""twin for agent/monitoring/gateway_health_export.py:_emit_snapshot_events."""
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
    PY_FN = "_emit_snapshot_events"
    C_FN = "_emit_snapshot_events"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            orig_cfg = mod._gateway_health_config
            orig_read = mod._read_runtime_snapshot
            orig_emit = mod.emitter.emit
            seen = []
            try:
                mod._gateway_health_config = lambda cfg: {"diagnostic_events_enabled": True}
                mod._read_runtime_snapshot = lambda cfg, events_only=False: types.SimpleNamespace(events=[{"event": "gateway_health"}])
                mod.emitter.emit = lambda ev: seen.append(ev.get("event"))
                mod._emit_snapshot_events({})
                n1 = len(seen)
                mod._gateway_health_config = lambda cfg: {"diagnostic_events_enabled": False}
                mod._emit_snapshot_events({})
                return "%d:%s" % (n1, seen)
            finally:
                mod._gateway_health_config = orig_cfg
                mod._read_runtime_snapshot = orig_read
                mod.emitter.emit = orig_emit
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
