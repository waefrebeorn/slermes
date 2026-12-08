"""twin for hermes_cli/profiles.py:list_profile_names."""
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
    PY_FN = "list_profile_names"
    C_FN = "list_profile_names"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-listn-"))
            orig = mod._iter_named_profile_dirs
            try:
                mod._iter_named_profile_dirs = lambda: [d / "profiles" / "prof-a", d / "profiles" / "prof-b"]
                return ",".join(mod.list_profile_names())
            finally:
                mod._iter_named_profile_dirs = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
