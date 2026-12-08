"""twin for hermes_cli/observability/shared_metrics.py:_record_counter_in_transaction."""
import json
import os
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics.py"
    PY_FN = "_record_counter_in_transaction"
    C_FN = "_record_counter_in_transaction"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("SharedMetricsStore")
        if owner_cls is None:
            return "noclass"
        d = Path(tempfile.mkdtemp(prefix="ve-metrics-"))
        obj = owner_cls(database_path=d / "metrics.db", outbox_directory=d / "outbox")
        try:
            with obj._connection() as conn:
                owner_cls._record_counter_in_transaction(conn, self._mod.MODEL_ROUTE_METRIC, {"call_role": "primary", "error_class": "none", "outcome": "success", "ttft_bucket": "unknown", "model": "gpt-5", "provider": "openai"}, {"hermes_version": "0.0.0", "os_family": "windows", "architecture": "x86_64", "install_method": "git"}, "2026-01-02", 2)
            snap = obj.counter_snapshot()
            return "%d:%d" % (len(snap), snap[0]["value"] if snap else 0)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
