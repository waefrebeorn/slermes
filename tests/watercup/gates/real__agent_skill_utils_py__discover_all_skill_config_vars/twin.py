"""twin for agent/skill_utils.py:discover_all_skill_config_vars."""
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
    PY_FN = "discover_all_skill_config_vars"
    C_FN = "discover_all_skill_config_vars"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "get_disabled_skill_names"):
            saved["get_disabled_skill_names"] = getattr(mod, "get_disabled_skill_names")
        if hasattr(mod, "get_all_skills_dirs"):
            saved["get_all_skills_dirs"] = getattr(mod, "get_all_skills_dirs")
        try:
            if "get_disabled_skill_names" in saved:
                mod.get_disabled_skill_names = lambda: set()
            if "get_all_skills_dirs" in saved:
                mod.get_all_skills_dirs = lambda: []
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
