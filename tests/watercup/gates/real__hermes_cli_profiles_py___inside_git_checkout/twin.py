"""twin for hermes_cli/profiles.py:_inside_git_checkout."""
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
    PY_MODULE = "hermes_cli/profiles.py"
    PY_FN = "_inside_git_checkout"
    C_FN = "_inside_git_checkout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-gitco-"))
            repo = d / "repo"
            (repo / ".git").mkdir(parents=True)
            sub = repo / "sub"
            sub.mkdir()
            a = mod._inside_git_checkout(sub)
            b = mod._inside_git_checkout(d / "plain")
            return "%s:%s" % (a, b)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
