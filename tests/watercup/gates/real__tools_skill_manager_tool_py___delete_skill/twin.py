"""twin for tools/skill_manager_tool.py:_delete_skill."""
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
    PY_FN = "_delete_skill"
    C_FN = "_delete_skill"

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
                sd = skills / "delskill"
                sd.mkdir(parents=True)
                (sd / "SKILL.md").write_text("---\nname: delskill\ndescription: Del desc.\n---\nbody\n", encoding="utf-8")
                err = mod._delete_skill("delskill", absorbed_into="delskill")
                r = mod._delete_skill("delskill")
                return "%s:%s:%s" % ("cannot equal" in str(err.get("message", "")), r.get("success"), sd.exists())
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
