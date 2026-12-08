"""twin for agent/curator_backup.py:_restore_excluded_subtrees."""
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
    PY_MODULE = "agent/curator_backup.py"
    PY_FN = "_restore_excluded_subtrees"
    C_FN = "_restore_excluded_subtrees"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-excl-"))
            staged = d / "staged"
            skills = d / "skills"
            (staged / "skillA" / ".git").mkdir(parents=True)
            (staged / "skillA" / ".git" / "config").write_text("gitconfig", encoding="utf-8")
            (staged / "skillA" / "SKILL.md").write_text("x", encoding="utf-8")
            (staged / "skillB" / ".hub").mkdir(parents=True)
            (staged / "skillB" / ".hub" / "x").write_text("hub", encoding="utf-8")
            (skills / "skillA").mkdir(parents=True)
            failed = mod._restore_excluded_subtrees(staged, skills)
            return "%s:%s:%s" % ((skills / "skillA" / ".git" / "config").exists(), failed, (staged / "skillB" / ".hub" / "x").exists())
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
