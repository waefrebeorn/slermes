"""twin for agent/curator_backup.py:_load_config."""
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
    PY_FN = "_load_config"
    C_FN = "_load_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            seen = {}
            def _fake(*a, **k):
                seen["args"] = a
                seen["kwargs"] = k
                return {"keep": 7}
            orig = mod._read_config_section
            try:
                mod._read_config_section = _fake
                out = mod._load_config()
                return "%s:%s:%s" % (out.get("keep"), seen["args"], seen["kwargs"].get("label"))
            finally:
                mod._read_config_section = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
