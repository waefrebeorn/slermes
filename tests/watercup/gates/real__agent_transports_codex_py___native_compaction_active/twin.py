"""twin for agent/transports/codex.py:_native_compaction_active."""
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
    PY_MODULE = "agent/transports/codex.py"
    PY_FN = "_native_compaction_active"
    C_FN = "_native_compaction_active"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._native_compaction_active
            return "%s:%s:%s:%s" % (f(None), f([]), f([{"type": "x"}]), f("str"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
