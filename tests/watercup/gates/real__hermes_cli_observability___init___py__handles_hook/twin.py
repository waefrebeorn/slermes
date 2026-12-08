"""twin for hermes_cli/observability/__init__.py:handles_hook."""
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
    PY_MODULE = "hermes_cli/observability/__init__.py"
    PY_FN = "handles_hook"
    C_FN = "handles_hook"

    def call(self, inp, inputs, idx=0):
        try:
            return "%s" % self._mod.handles_hook("no_such_hook_xyz")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
