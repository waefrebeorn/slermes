"""twin for tools/skill_manager_tool.py:_skill_not_found_error."""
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
    PY_FN = "_skill_not_found_error"
    C_FN = "_skill_not_found_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("agent.file_safety")
            fake = types.ModuleType("agent.file_safety")
            fake._resolve_active_profile_name = lambda: "mainprof"
            orig_find = mod._find_skill_in_other_profiles
            try:
                sys.modules["agent.file_safety"] = fake
                mod._find_skill_in_other_profiles = lambda name: []
                a = mod._skill_not_found_error("foo")
                mod._find_skill_in_other_profiles = lambda name: [("work", Path("/x/skills/foo"))]
                b = mod._skill_not_found_error("foo")
                return "%s:%s:%s" % (a.startswith("Skill 'foo' not found in active profile 'mainprof'."), "'work'" in b, "switch profiles" in b)
            finally:
                mod._find_skill_in_other_profiles = orig_find
                if saved is None:
                    sys.modules.pop("agent.file_safety", None)
                else:
                    sys.modules["agent.file_safety"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
