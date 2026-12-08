"""twin for hermes_cli/profiles.py:get_profile_export_path."""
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
    PY_FN = "get_profile_export_path"
    C_FN = "get_profile_export_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-exppath-"))
            home = d / "home"
            home.mkdir(parents=True)
            orig = mod._get_default_hermes_home
            try:
                mod._get_default_hermes_home = lambda: home
                p = mod.get_profile_export_path("MyWork", timestamp="20260101-120000")
                return "%s:%s:%s" % (p.name == "mywork-20260101-120000.tar.gz", p.parent.name, p.suffix)
            finally:
                mod._get_default_hermes_home = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
