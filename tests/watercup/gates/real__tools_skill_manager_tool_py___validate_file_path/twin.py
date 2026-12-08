"""twin for tools/skill_manager_tool.py:_validate_file_path."""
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
    PY_FN = "_validate_file_path"
    C_FN = "_validate_file_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._validate_file_path
            a = f("")
            b = f("../evil.md")
            c = f("SKILL.md")
            d = f("myskill/SKILL.md")
            e = f("references/api.md")
            g = f("random/x.md")
            h = f("references")
            return "%s|%s|%s|%s|%s|%s|%s" % (a, "traversal" in b, c, d, e, "must be under" in g, "not just a directory" in h)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
