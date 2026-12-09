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
                # Strengthened: the generated twin stubbed four
                # fixed configs for every input. Stub the fixture
                # config section instead (absent -> {}).
                mod._load_config = lambda: fx["cfg"] if "cfg" in fx else {}
                return str(mod.get_keep())
            finally:
                mod._load_config = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
