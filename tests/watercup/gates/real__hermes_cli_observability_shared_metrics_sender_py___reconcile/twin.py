"""twin for hermes_cli/observability/shared_metrics_sender.py:_reconcile."""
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
    PY_FN = "_reconcile"
    C_FN = "_reconcile"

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
            sender = SenderCls(store, EP, post=lambda *a, **k: None, sleep=lambda s: None, now=lambda: NOW)
            sender._reconcile(send_enabled=True)
            with store._connection() as conn:
                rows = conn.execute("SELECT opened_at, last_confirmed_at FROM send_consent_windows ORDER BY rowid").fetchall()
            return "%d:%s:%s" % (len(rows), rows[0][0] if rows else "-", rows[0][1] if rows else "-")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
