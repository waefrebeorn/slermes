"""twin for hermes_cli/observability/shared_metrics_sender.py:_defer."""
import json
import os
import sqlite3
import sys
import tempfile
import threading
import types
import urllib.error
import urllib.request
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics_sender.py"
    PY_FN = "_defer"
    C_FN = "_defer"

    def call(self, inp, inputs, idx=0):
        import importlib as _il
        _SM = _il.import_module("hermes_cli.observability.shared_metrics")
        StoreCls = _SM.SharedMetricsStore
        SenderCls = vars(self._mod).get("SharedMetricsSender")
        if SenderCls is None or StoreCls is None:
            return "noclass"
        d = Path(tempfile.mkdtemp(prefix="ve-sender-"))
        store = StoreCls(database_path=d / "metrics.db", outbox_directory=d / "outbox")
        NOW = datetime(2026, 1, 2, 12, 0, 0, tzinfo=timezone.utc)
        EP = "https://example.invalid/telemetry"
        try:
            with store._connection() as conn:
                conn.execute("INSERT INTO package_outbox (package_id, period_start, period_end, payload_json, created_at, exported_at, send_state, send_attempts, next_attempt_at, claim_token) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)", ("pkg-1", "2026-01-01T00:00:00Z", "2026-01-02T00:00:00Z", json.dumps({"install_id": "inst-1"}), "2026-01-02T00:00:00Z", "2026-01-02T00:01:00Z", "pending", 0, "2026-01-02T12:01:00Z", "tok1"))
            sender = SenderCls(store, EP, post=lambda *a, **k: None, sleep=lambda s: None, now=lambda: NOW)
            sender._defer("pkg-1", 60, "boom", token="tok1")
            with store._connection() as conn:
                row = conn.execute("SELECT next_attempt_at, last_error, send_state FROM package_outbox WHERE package_id = ?", ("pkg-1",)).fetchone()
            return "%s:%s:%s" % (row[0], row[1], row[2])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
