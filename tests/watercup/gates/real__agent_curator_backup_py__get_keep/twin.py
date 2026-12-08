"""twin for agent/curator_backup.py:get_keep."""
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
    PY_MODULE = "agent/curator_backup.py"
    PY_FN = "get_keep"
    C_FN = "get_keep"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            orig = mod._load_config
            try:
                mod._load_config = lambda: {"keep": "notanint"}
                a = mod.get_keep()
                mod._load_config = lambda: {"keep": 9}
                b = mod.get_keep()
                mod._load_config = lambda: {"keep": 0}
                c = mod.get_keep()
                mod._load_config = lambda: {}
                d = mod.get_keep()
                return "%s|%s|%s|%s" % (a, b, c, d)
            finally:
                mod._load_config = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
