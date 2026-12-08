"""twin for tools/skills_hub.py:append_audit_log."""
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
    PY_FN = "append_audit_log"
    C_FN = "append_audit_log"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-audit-"))
            log = d / "sub" / "audit.log"
            orig = mod._audit_log
            try:
                mod._audit_log = lambda: log
                mod.append_audit_log("install", "myskill", "github", "trusted", "ok", "extra-info")
                lines = log.read_text(encoding="utf-8").splitlines()
                parts = lines[0].split(" ") if lines else []
                return "%s:%s:%s:%d" % (parts[1] if len(parts) > 1 else "-", parts[2] if len(parts) > 2 else "-", parts[3] if len(parts) > 3 else "-", len(parts))
            finally:
                mod._audit_log = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
