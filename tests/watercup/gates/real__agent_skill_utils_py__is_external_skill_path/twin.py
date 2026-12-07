"""twin for agent/skill_utils.py:is_external_skill_path."""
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
    PY_FN = "is_external_skill_path"
    C_FN = "is_external_skill_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        for _n in ("get_external_skills_dirs", "get_project_skills_dirs"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        try:
            if "get_external_skills_dirs" in saved:
                mod.get_external_skills_dirs = lambda: []
            if "get_project_skills_dirs" in saved:
                mod.get_project_skills_dirs = lambda: []
            target = Path(tempfile.mkdtemp()) / "SKILL.md"
            return str(self._fn(str(target)))
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
