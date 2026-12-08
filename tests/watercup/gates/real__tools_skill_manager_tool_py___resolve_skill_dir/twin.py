"""twin for tools/skill_manager_tool.py:_resolve_skill_dir."""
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
    PY_FN = "_resolve_skill_dir"
    C_FN = "_resolve_skill_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import agent.skill_utils as _su
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-resolve-"))
            skills = d / "skills"
            orig_dir = mod._skills_dir
            orig_create = _su.get_skill_create_dir
            try:
                mod._skills_dir = lambda: skills
                _su.get_skill_create_dir = lambda: None
                a = mod._resolve_skill_dir("myskill", "cat")
                b = mod._resolve_skill_dir("myskill")
                return "%s:%s:%s:%s" % (a.name, a.parent.name, b.name, b.parent.name)
            finally:
                mod._skills_dir = orig_dir
                _su.get_skill_create_dir = orig_create
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
