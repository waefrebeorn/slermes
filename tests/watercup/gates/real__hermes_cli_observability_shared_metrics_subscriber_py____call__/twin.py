"""twin for hermes_cli/observability/shared_metrics_subscriber.py:__call__."""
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
    PY_MODULE = "hermes_cli/observability/shared_metrics_subscriber.py"
    PY_FN = "SharedMetricsSubscriber.__call__"
    C_FN = "__call__"

    def call(self, inp, inputs, idx=0):
        import importlib as _il
        _SM = _il.import_module("hermes_cli.observability.shared_metrics")
        StoreCls = _SM.SharedMetricsStore
        SubCls = vars(self._mod).get("SharedMetricsSubscriber")
        if SubCls is None or StoreCls is None:
            return "noclass"
        d = Path(tempfile.mkdtemp(prefix="ve-sub-"))
        store = StoreCls(database_path=d / "metrics.db", outbox_directory=d / "outbox")
        obj = SubCls(store, "0.0.0")
        try:
            before = len(store.counter_snapshot())
            ev = types.SimpleNamespace(metadata=None)
            obj(ev)
            return "%d:%d:%s" % (before, len(store.counter_snapshot()), obj._active)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
