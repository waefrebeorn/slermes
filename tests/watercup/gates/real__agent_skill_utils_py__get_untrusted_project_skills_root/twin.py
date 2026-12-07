"""twin for agent/skill_utils.py:get_untrusted_project_skills_root."""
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
    PY_FN = "get_untrusted_project_skills_root"
    C_FN = "get_untrusted_project_skills_root"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_current_project_root", None)
        try:
            if saved is not None:
                mod._current_project_root = lambda trusted=False: None
            r = self._fn()
            return "None" if r is None else "value"
        finally:
            if saved is not None:
                mod._current_project_root = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
