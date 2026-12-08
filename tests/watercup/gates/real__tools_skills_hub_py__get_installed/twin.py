"""twin for tools/skills_hub.py:get_installed."""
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
    PY_MODULE = "tools/skills_hub.py"
    PY_FN = "get_installed"
    C_FN = "get_installed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-lockg-"))
            LockCls = vars(mod).get("HubLockFile")
            lf = LockCls(d / "lock.json")
            missing = lf.get_installed("myskill")
            lf.record_install("myskill", "github", "owner/myskill", "trusted", "ok", "abc123", "skills/myskill", ["SKILL.md"])
            got = lf.get_installed("myskill")
            return "%s:%s" % (missing is None, got["identifier"] if got else "-")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
