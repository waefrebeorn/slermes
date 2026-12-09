"""twin for agent/curator_backup.py:_count_skill_files."""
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
    PY_FN = "_count_skill_files"
    C_FN = "_count_skill_files"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-count-"))
            # Strengthened: the generated twin built one fixed
            # tree for every input. Build the fixture tree.
            for rel in (fx.get("files") or []):
                if not isinstance(rel, str) or not rel:
                    continue
                p = d / rel
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_text("x", encoding="utf-8")
            n = mod._count_skill_files(d)
            return "%d" % n
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
