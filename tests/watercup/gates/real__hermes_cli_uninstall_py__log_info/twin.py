"""twin for hermes_cli/uninstall.py:log_info."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/uninstall.py"
    PY_FN = "log_info"
    C_FN = "log_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctx
            mod = self._mod
            buf = io.StringIO()
            with _ctx.redirect_stdout(buf):
                mod.log_info("hello-info")
            out = buf.getvalue()
            return "%s:%s" % ("hello-info" in out, out.strip().endswith("hello-info"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
