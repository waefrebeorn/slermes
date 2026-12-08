"""twin for hermes_cli/profiles.py:profile_matches_home."""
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
    PY_FN = "profile_matches_home"
    C_FN = "profile_matches_home"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-match-"))
            home = d / "home"
            orig = mod._get_default_hermes_home
            try:
                mod._get_default_hermes_home = lambda: home
                a = mod.profile_matches_home("work", home / "profiles" / "work")
                b = mod.profile_matches_home("default", home)
                c = mod.profile_matches_home("work", home / "other")
                e = mod.profile_matches_home("bad name!")
                return "%s:%s:%s:%s" % (a, b, c, e)
            finally:
                mod._get_default_hermes_home = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
