"""twin for agent/skill_utils.py:get_all_skills_dirs."""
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
    PY_FN = "get_all_skills_dirs"
    C_FN = "get_all_skills_dirs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "get_skill_search_roots"):
            saved["get_skill_search_roots"] = getattr(mod, "get_skill_search_roots")
        try:
            if "get_skill_search_roots" in saved:
                mod.get_skill_search_roots = lambda include_project=False: []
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
