"""twin for tools/skills_hub.py:list_installed."""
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
    PY_FN = "list_installed"
    C_FN = "list_installed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-lockl-"))
            LockCls = vars(mod).get("HubLockFile")
            lf = LockCls(d / "lock.json")
            lf.record_install("a-skill", "github", "owner/a-skill", "trusted", "ok", "h1", "skills/a-skill", ["SKILL.md"])
            lf.record_install("b-skill", "clawhub", "@me/b-skill", "caution", "warn", "h2", "skills/b-skill", ["SKILL.md"])
            names = sorted(e["name"] for e in lf.list_installed())
            return "%s:%d" % (",".join(names), len(names))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
