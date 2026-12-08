"""twin for hermes_cli/uninstall.py:log_success."""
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
    PY_FN = "log_success"
    C_FN = "log_success"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctx
            mod = self._mod
            buf = io.StringIO()
            with _ctx.redirect_stdout(buf):
                mod.log_success("done-ok")
            out = buf.getvalue()
            return "%s:%s" % ("done-ok" in out, out.strip().endswith("done-ok"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
