"""twin for hermes_cli/profiles.py:set_profile_display_name."""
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
    PY_FN = "set_profile_display_name"
    C_FN = "set_profile_display_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-disp-"))
            home = d / "home"
            pd = home / "profiles" / "agentx"
            pd.mkdir(parents=True)
            orig = mod._get_default_hermes_home
            try:
                mod._get_default_hermes_home = lambda: home
                r = mod.set_profile_display_name("agentx", "  Pretty Name ")
                meta = mod.read_profile_meta(pd)
                err = "none"
                try:
                    mod.set_profile_display_name("agentx", "x" * 65)
                except ValueError:
                    err = "ValueError"
                return "%s:%s:%s" % (r, meta["display_name"], err)
            finally:
                mod._get_default_hermes_home = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
