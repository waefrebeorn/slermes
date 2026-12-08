"""twin for tools/skill_manager_tool.py:_find_skill_in_other_profiles."""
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
    PY_FN = "_find_skill_in_other_profiles"
    C_FN = "_find_skill_in_other_profiles"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import hermes_constants as _hc
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-otherp-"))
            root = d / "home"
            (root / "skills" / "other-skill").mkdir(parents=True)
            (root / "skills" / "other-skill" / "SKILL.md").write_text("---\nname: other-skill\ndescription: O\n---\nbody\n", encoding="utf-8")
            (root / "profiles" / "work" / "skills" / "work-skill").mkdir(parents=True)
            (root / "profiles" / "work" / "skills" / "work-skill" / "SKILL.md").write_text("---\nname: work-skill\ndescription: W\n---\nbody\n", encoding="utf-8")
            active = d / "active" / "skills"
            active.mkdir(parents=True)
            orig_dir = mod._skills_dir
            orig_root = _hc.get_default_hermes_root
            try:
                mod._skills_dir = lambda: active
                _hc.get_default_hermes_root = lambda: root
                a = mod._find_skill_in_other_profiles("other-skill")
                b = mod._find_skill_in_other_profiles("work-skill")
                c = mod._find_skill_in_other_profiles("nope")
                return "%s|%s|%d" % (a[0][0] if a else "-", b[0][0] if b else "-", len(c))
            finally:
                mod._skills_dir = orig_dir
                _hc.get_default_hermes_root = orig_root
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
