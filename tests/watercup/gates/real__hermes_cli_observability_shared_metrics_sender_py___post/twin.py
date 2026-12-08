"""twin for hermes_cli/observability/shared_metrics_sender.py:_post."""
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
    PY_FN = "_post"
    C_FN = "_post"

    def call(self, inp, inputs, idx=0):
        class _FakeResp:
            status = 202
            headers = {"Retry-After": "7"}
            def read(self, n=-1):
                return b"ok"
            def __enter__(self):
                return self
            def __exit__(self, *a):
                return False
        _orig = urllib.request.urlopen
        try:
            urllib.request.urlopen = lambda req, timeout=0: _FakeResp()
            resp = self._mod._post("https://example.invalid/telemetry", b"hello", timeout=5)
            return "%d:%s:%s" % (resp.status, resp.retry_after, resp.body)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            urllib.request.urlopen = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
