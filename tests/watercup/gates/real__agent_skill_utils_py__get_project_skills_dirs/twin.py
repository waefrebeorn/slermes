"""twin for agent/skill_utils.py:get_project_skills_dirs."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/skill_utils.py"
    PY_FN = "get_project_skills_dirs"
    C_FN = "get_project_skills_dirs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "_current_project_root"):
            saved["_current_project_root"] = getattr(mod, "_current_project_root")
        try:
            if "_current_project_root" in saved:
                mod._current_project_root = lambda trusted=True: None
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
