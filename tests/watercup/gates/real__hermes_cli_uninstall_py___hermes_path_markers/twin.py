"""twin for hermes_cli/uninstall.py:_hermes_path_markers."""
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
    PY_FN = "_hermes_path_markers"
    C_FN = "_hermes_path_markers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            home = Path("C:/Users/x/hermes")
            a = mod._hermes_path_markers(home)
            b = mod._hermes_path_markers(home, include_managed_bin=True)
            return "%d:%s:%d:%s" % (len(a), a[0].endswith("hermes-agent"), len(b), b[-1].endswith("bin"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
