"""twin for tools/computer_use/cua_backend.py:_linux_session_locked."""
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
    PY_MODULE = "tools/computer_use/cua_backend.py"
    PY_FN = "_linux_session_locked"
    C_FN = "_linux_session_locked"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            v = self._mod._linux_session_locked()
            return "%s:%s" % (type(v).__name__, v is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
