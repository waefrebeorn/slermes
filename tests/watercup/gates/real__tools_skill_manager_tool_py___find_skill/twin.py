"""twin for tools/skill_manager_tool.py:_find_skill."""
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
    PY_FN = "_find_skill"
    C_FN = "_find_skill"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import agent.skill_utils as _su
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-find-"))
            skills = d / "skills"
            (skills / "alpha").mkdir(parents=True)
            (skills / "alpha" / "SKILL.md").write_text("---\nname: alpha\ndescription: A\n---\nbody\n", encoding="utf-8")
            (skills / "cat" / "beta").mkdir(parents=True)
            (skills / "cat" / "beta" / "SKILL.md").write_text("---\nname: beta\ndescription: B\n---\nbody\n", encoding="utf-8")
            (skills / "gamma").mkdir(parents=True)
            (skills / "gamma" / "SKILL.md").write_text("---\nname: delta-name\ndescription: G\n---\nbody\n", encoding="utf-8")
            orig_dir = mod._skills_dir
            orig_all = _su.get_all_skills_dirs
            try:
                mod._skills_dir = lambda: skills
                _su.get_all_skills_dirs = lambda: [skills]
                a = mod._find_skill("alpha")
                b = mod._find_skill("cat/beta")
                c = mod._find_skill("delta-name")
                e = mod._find_skill("missing")
                return "%s|%s|%s|%s" % (a["path"].name if a else "-", b["path"].name if b else "-", c["path"].name if c else "-", e)
            finally:
                mod._skills_dir = orig_dir
                _su.get_all_skills_dirs = orig_all
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
