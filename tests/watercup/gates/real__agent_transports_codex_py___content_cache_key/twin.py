"""twin for agent/transports/codex.py:_content_cache_key."""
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
    PY_FN = "_content_cache_key"
    C_FN = "_content_cache_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._content_cache_key
            tools1 = [{"name": "b_tool"}, {"name": "a_tool"}]
            tools2 = [{"name": "a_tool"}, {"name": "b_tool"}]
            a = f("Inst", tools1, "scope1")
            b = f("Inst", tools2, "scope1")
            c = f("", None)
            return "%s:%s:%s:%s" % (len(a) if a else 0, a == b, c is None, (a or "").startswith("pck_"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
