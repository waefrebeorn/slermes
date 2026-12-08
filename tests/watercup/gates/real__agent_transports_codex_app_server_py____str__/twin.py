"""twin for agent/transports/codex_app_server.py:__str__."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/transports/codex_app_server.py"
    PY_FN = "__str__"
    C_FN = "__str__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Err = vars(mod).get("CodexAppServerError")
            TErr = vars(mod).get("CodexAppServerTransportError")
            a = str(Err(code=-32000, message="boom"))
            b = str(TErr(code=-32000, message="gone"))
            return "%s|%s" % (a, b)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
