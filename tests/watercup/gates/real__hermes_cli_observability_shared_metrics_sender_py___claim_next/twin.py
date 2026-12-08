"""twin for hermes_cli/observability/shared_metrics_sender.py:_claim_next."""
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
    PY_FN = "_claim_next"
    C_FN = "_claim_next"

    def call(self, inp, inputs, idx=0):
        import importlib as _il
        _SM = _il.import_module("hermes_cli.observability.shared_metrics")
        StoreCls = _SM.SharedMetricsStore
        SenderCls = vars(self._mod).get("SharedMetricsSender")
        RespCls = vars(self._mod).get("_Response")
        if SenderCls is None or StoreCls is None:
            return "noclass"
        d = Path(tempfile.mkdtemp(prefix="ve-sender-"))
        store = StoreCls(database_path=d / "metrics.db", outbox_directory=d / "outbox")
        NOW = datetime(2026, 1, 2, 12, 0, 0, tzinfo=timezone.utc)
        EP = "https://example.invalid/telemetry"
        store.record_counter(_SM.MODEL_ROUTE_METRIC, {"call_role": "primary", "error_class": "none", "outcome": "success", "ttft_bucket": "unknown", "model": "gpt-5", "provider": "openai"}, {"hermes_version": "0.0.0", "os_family": "windows", "architecture": "x86_64", "install_method": "git"})
        store.create_and_export_package()
        with store._connection() as conn:
            conn.execute("INSERT INTO send_consent_windows (opened_at, last_confirmed_at, closed_at) VALUES (?, ?, ?)", ("2000-01-01T00:00:00Z", "2999-01-01T00:00:00Z", None))
        calls = []
        def _fake_post(endpoint, body, timeout=0):
            calls.append((endpoint, len(body)))
            return RespCls(202, None, "ok")
        sender = SenderCls(store, EP, post=_fake_post, sleep=lambda s: None, now=lambda: NOW, consent_check=lambda: True)
        try:
            pkg = sender._claim_next(NOW, set())
            with store._connection() as conn:
                row = conn.execute("SELECT send_state, send_attempts FROM package_outbox").fetchone()
            return "%s:%s:%d:%d:%s" % (pkg is not None, pkg.get("skip") if pkg else "-", len(pkg.get("claim_token", "")) if pkg else 0, row[1], row[0])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
