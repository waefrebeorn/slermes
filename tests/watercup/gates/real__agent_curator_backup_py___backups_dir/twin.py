"""twin for agent/curator_backup.py:_backups_dir."""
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
    PY_FN = "_backups_dir"
    C_FN = "_backups_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import hermes_constants as _hc
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-backupsdir-"))
            orig = _hc.get_hermes_home
            try:
                _hc.get_hermes_home = lambda: d
                p = mod._backups_dir()
                return "%s:%s" % (p.name, p.parent.name)
            finally:
                _hc.get_hermes_home = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
