"""twin for agent/monitoring/gateway_health_export.py:_read_cron_snapshot."""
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
    PY_FN = "_read_cron_snapshot"
    C_FN = "_read_cron_snapshot"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("agent.monitoring.cron_health")
            fake = types.ModuleType("agent.monitoring.cron_health")
            fake.build_cron_health_snapshot = lambda: "cron-snap"
            try:
                sys.modules["agent.monitoring.cron_health"] = fake
                return "%s" % (mod._read_cron_snapshot(),)
            finally:
                if saved is None:
                    sys.modules.pop("agent.monitoring.cron_health", None)
                else:
                    sys.modules["agent.monitoring.cron_health"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
