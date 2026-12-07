"""twin for agent/skill_utils.py:get_skill_create_dir."""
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
    PY_FN = "get_skill_create_dir"
    C_FN = "get_skill_create_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_skills_cfg_get", None)
        try:
            if saved is not None:
                mod._skills_cfg_get = lambda key: None
            r = self._fn()
            return "None" if r is None else str(Path(r).name)
        finally:
            if saved is not None:
                mod._skills_cfg_get = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
