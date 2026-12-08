"""twin for hermes_cli/observability/shared_metrics_sender.py:_still_consented."""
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
    PY_FN = "_still_consented"
    C_FN = "_still_consented"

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
        def _boom():
            raise RuntimeError("x")
        try:
            s1 = SenderCls(store, EP, consent_check=None)
            s2 = SenderCls(store, EP, consent_check=lambda: False)
            s3 = SenderCls(store, EP, consent_check=_boom)
            return "%s:%s:%s" % (s1._still_consented(), s2._still_consented(), s3._still_consented())
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
