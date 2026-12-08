"""twin for hermes_cli/observability/shared_metrics.py:_package_metric."""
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
    PY_FN = "_package_metric"
    C_FN = "_package_metric"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("SharedMetricsStore")
        if owner_cls is None:
            return "noclass"
        conn = sqlite3.connect(":memory:")
        conn.row_factory = sqlite3.Row
        conn.execute("CREATE TABLE t (metric_name TEXT, dimensions_json TEXT, value INTEGER, packaged_value INTEGER)")
        _dims = fx.get("dims")
        if isinstance(_dims, str):
            try:
                _dims = json.loads(_dims)
            except Exception:
                _dims = None
        if not isinstance(_dims, dict) or not _dims:
            _dims = {"call_role": "primary", "error_class": "none", "outcome": "success", "ttft_bucket": "unknown", "model": "gpt-5", "provider": "openai"}
        conn.execute("INSERT INTO t VALUES (?, ?, ?, ?)", (self._mod.MODEL_ROUTE_METRIC, json.dumps(_dims), 3, 1))
        row = conn.execute("SELECT * FROM t").fetchone()
        return str(owner_cls._package_metric(row))[:120]


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
