"""twin for tools/skill_manager_tool.py:_validate_category."""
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
    PY_MODULE = "tools/skill_manager_tool.py"
    PY_FN = "_validate_category"
    C_FN = "_validate_category"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._validate_category
            a = f(None)
            b = f("  ")
            c = f("devops")
            d = f("bad/name")
            e = f(5)
            return "%s|%s|%s|%s|%s" % (a is None, b is None, c is None, "Invalid category" in d, e)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
