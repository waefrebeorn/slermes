"""twin for agent/skill_utils.py:get_disabled_skill_names."""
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
    PY_FN = "get_disabled_skill_names"
    C_FN = "get_disabled_skill_names"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "_skills_cfg"):
            saved["_skills_cfg"] = getattr(mod, "_skills_cfg")
        try:
            if "_skills_cfg" in saved:
                mod._skills_cfg = lambda: None
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, (set, frozenset, list)) else str(r)
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
