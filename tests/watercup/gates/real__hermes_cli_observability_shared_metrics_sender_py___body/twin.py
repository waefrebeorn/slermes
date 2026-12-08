"""twin for hermes_cli/observability/shared_metrics_sender.py:_body."""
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
    PY_FN = "_body"
    C_FN = "_body"

    def call(self, inp, inputs, idx=0):
        SenderCls = vars(self._mod).get("SharedMetricsSender")
        if SenderCls is None:
            return "noclass"
        out = SenderCls._body(json.dumps({"b": 1, "install_id": "old", "a": 2}), "inst-9")
        return out.decode("utf-8")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
