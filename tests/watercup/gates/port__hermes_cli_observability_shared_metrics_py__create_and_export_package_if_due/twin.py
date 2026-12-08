"""twin for hermes_cli/observability/shared_metrics.py:create_and_export_package_if_due."""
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
    PY_FN = "create_and_export_package_if_due"
    C_FN = "sm_create_and_export_package_if_due"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("SharedMetricsStore")
        if owner_cls is None:
            return "noclass"
        d = Path(tempfile.mkdtemp(prefix="ve-metrics-"))
        obj = owner_cls(database_path=d / "metrics.db", outbox_directory=d / "outbox")
        obj.record_counter(self._mod.MODEL_ROUTE_METRIC, {"call_role": "primary", "error_class": "none", "outcome": "success", "ttft_bucket": "unknown", "model": "gpt-5", "provider": "openai"}, {"hermes_version": "0.0.0", "os_family": "windows", "architecture": "x86_64", "install_method": "git"})
        try:
            paths = obj.create_and_export_package_if_due()
            return "%d:%d" % (len(paths), len(obj.counter_snapshot()))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
