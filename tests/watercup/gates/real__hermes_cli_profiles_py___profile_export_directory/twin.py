"""twin for hermes_cli/profiles.py:_profile_export_directory."""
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
    PY_FN = "_profile_export_directory"
    C_FN = "_profile_export_directory"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-expdir-"))
            home = d / "home"
            home.mkdir(parents=True)
            orig = mod._get_default_hermes_home
            try:
                mod._get_default_hermes_home = lambda: home
                p = mod._profile_export_directory()
                return "%s:%s" % (p == home / "profile-exports", p.name)
            finally:
                mod._get_default_hermes_home = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
