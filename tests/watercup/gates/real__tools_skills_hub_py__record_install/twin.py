"""twin for tools/skills_hub.py:record_install."""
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
    PY_FN = "record_install"
    C_FN = "record_install"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-lock-"))
            LockCls = vars(mod).get("HubLockFile")
            lf = LockCls(d / "lock.json")
            lf.record_install("myskill", "github", "owner/myskill", "trusted", "ok", "abc123", "skills/myskill", ["SKILL.md"])
            entry = lf.get_installed("myskill")
            return "%s:%s:%s" % (entry["source"], entry["content_hash"], entry["install_path"].endswith("myskill"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
