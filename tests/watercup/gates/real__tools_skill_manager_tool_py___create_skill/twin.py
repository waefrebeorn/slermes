"""twin for tools/skill_manager_tool.py:_create_skill."""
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
    PY_FN = "_create_skill"
    C_FN = "_create_skill"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import agent.skill_utils as _su
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-sm-"))
            skills = d / "skills"
            skills.mkdir(parents=True)
            orig_dir = mod._skills_dir
            orig_all = _su.get_all_skills_dirs
            orig_create = _su.get_skill_create_dir
            mod._skills_dir = lambda: skills
            _su.get_all_skills_dirs = lambda: [skills]
            _su.get_skill_create_dir = lambda: None
            try:
                content = "---\nname: zz-probe-skill-1\ndescription: Does probe things.\n---\n# Probe\n\nDo the thing.\n"
                r1 = mod._create_skill("zz-probe-skill-1", content)
                exists = (skills / "zz-probe-skill-1" / "SKILL.md").exists()
                r2 = mod._create_skill("zz-probe-skill-1", content)
                return "%s:%s:%s:%s" % (r1.get("success"), exists, r2.get("success"), "already exists" in str(r2.get("message", "")))
            finally:
                mod._skills_dir = orig_dir
                _su.get_all_skills_dirs = orig_all
                _su.get_skill_create_dir = orig_create
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
