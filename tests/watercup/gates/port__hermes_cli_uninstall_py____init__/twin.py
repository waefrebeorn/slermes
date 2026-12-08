"""twin for hermes_cli/uninstall.py:_UninstallArgs.__init__."""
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
    PY_FN = "_UninstallArgs.__init__"
    C_FN = "uni_init"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            ArgsCls = vars(mod).get("_UninstallArgs")
            a = ArgsCls(mode="full")
            b = ArgsCls(mode="gui", desktop_userdata=Path("x"))
            return "%s:%s:%s:%s" % (a.full, a.gui, a.yes, b.desktop_userdata == Path("x"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
