"""twin for tools/computer_use/cua_backend.py:_empty_discovery_reason."""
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
    PY_FN = "_empty_discovery_reason"
    C_FN = "_empty_discovery_reason"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            return self._mod._empty_discovery_reason()
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
