"""twin for hermes_cli/profiles.py:_migrate_profile_config_if_outdated."""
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
    PY_FN = "_migrate_profile_config_if_outdated"
    C_FN = "profile_migrate_config_if_outdated"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-mig-"))
            prof = d / "prof"
            prof.mkdir(parents=True)
            r = mod._migrate_profile_config_if_outdated(prof)
            return "%s:%s" % (r is None, (prof / "config.yaml").exists())
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
