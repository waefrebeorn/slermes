"""twin for hermes_cli/observability/shared_metrics_sender.py:_utc_now."""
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
    PY_FN = "_utc_now"
    C_FN = "_utc_now"

    def call(self, inp, inputs, idx=0):
        v = self._mod._utc_now()
        return "%s:%s" % (type(v).__name__, v.tzinfo is not None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
