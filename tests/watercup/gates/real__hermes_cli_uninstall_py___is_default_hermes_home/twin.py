"""twin for hermes_cli/uninstall.py:_is_default_hermes_home."""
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
    PY_FN = "_is_default_hermes_home"
    C_FN = "_is_default_hermes_home"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import hermes_constants as _hc
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-defhome-"))
            root = d / "home"
            root.mkdir(parents=True)
            orig = _hc.get_default_hermes_root
            try:
                _hc.get_default_hermes_root = lambda: root
                a = mod._is_default_hermes_home(root)
                b = mod._is_default_hermes_home(root / "profiles" / "x")
                return "%s:%s" % (a, b)
            finally:
                _hc.get_default_hermes_root = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
