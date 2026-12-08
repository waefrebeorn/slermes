"""twin for tools/computer_use/cua_backend.py:stop."""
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
    PY_FN = "stop"
    C_FN = "stop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Backend = vars(mod).get("CuaDriverBackend")
            obj = object.__new__(Backend)
            class _Stub:
                def __init__(self):
                    self.stopped = False
                def stop(self):
                    self.stopped = True
            obj._embedded_daemon = None
            obj._bridge = _Stub()
            obj._session = _Stub()
            obj._session._started = False
            obj.stop()
            return "%s:%s" % (obj._bridge.stopped, obj._session.stopped)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
