"""twin for agent/monitoring/gateway_health_export.py:_read_runtime_snapshot."""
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
    PY_FN = "_read_runtime_snapshot"
    C_FN = "_read_runtime_snapshot"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Metric = vars(mod).get("GatewayMetric")
            snap = types.SimpleNamespace(metrics=[Metric(name="hermes.gateway.up", value=1, attributes={"service": "gw"})])
            orig_gw = mod._read_gateway_snapshot
            orig_bg = mod._read_background_work_count
            orig_bgd = mod._read_background_delegations_count
            orig_mem = mod.build_memory_health_metrics
            orig_cron = mod._read_cron_snapshot
            try:
                mod._read_gateway_snapshot = lambda config: snap
                mod._read_background_work_count = lambda: 3
                mod._read_background_delegations_count = lambda: 2
                mod.build_memory_health_metrics = lambda base: [Metric(name="mem", value=5, attributes=base)]
                mod._read_cron_snapshot = lambda: types.SimpleNamespace(metrics=[Metric(name="cron", value=7, attributes={})])
                full = mod._read_runtime_snapshot({})
                names_full = ",".join(m.name for m in full.metrics)
                events = mod._read_runtime_snapshot({}, events_only=True)
                names_events = ",".join(m.name for m in events.metrics)
                return "%s|%s" % (names_full, names_events)
            finally:
                mod._read_gateway_snapshot = orig_gw
                mod._read_background_work_count = orig_bg
                mod._read_background_delegations_count = orig_bgd
                mod.build_memory_health_metrics = orig_mem
                mod._read_cron_snapshot = orig_cron
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
