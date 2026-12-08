"""twin for tools/skill_manager_tool.py:_validate_frontmatter."""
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
    PY_FN = "_validate_frontmatter"
    C_FN = "_validate_frontmatter"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._validate_frontmatter
            v = f("---\nname: x\ndescription: y\n---\nbody\n")
            a = f("")
            b = f("hello no fence")
            c = f("---\nname: x\ndescription: y\n")
            d = f("---\nname: x\n---\nbody\n")
            e = f("---\nname: x\ndescription: y\n---\n")
            return "%s|%s|%s|%s|%s|%s" % (v, a, b.startswith("SKILL.md must start"), "not closed" in c, "must include 'description'" in d, "must have content" in e)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
