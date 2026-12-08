"""twin for tools/skills_hub.py:__init__."""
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
    PY_FN = "__init__"
    C_FN = "__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-hubinit-"))
            skills = d / "skills"
            _SENT = object()
            orig = mod.__dict__.get("SKILLS_DIR", _SENT)
            mod.__dict__["SKILLS_DIR"] = skills
            try:
                JsonCls = vars(mod).get("_JsonStateFile")
                a = JsonCls(d / "x.json")
                LockCls = vars(mod).get("HubLockFile")
                b = LockCls()
                return "%s:%s" % (a.path == d / "x.json", b.path == skills / ".hub" / "lock.json")
            finally:
                if orig is _SENT:
                    mod.__dict__.pop("SKILLS_DIR", None)
                else:
                    mod.__dict__["SKILLS_DIR"] = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
