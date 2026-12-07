"""twin for agent/skill_utils.py:_project_trusted_dirs_from_config."""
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
    PY_FN = "_project_trusted_dirs_from_config"
    C_FN = "_project_trusted_dirs_from_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_skills_cfg_get", None)
        try:
            if saved is not None:
                mod._skills_cfg_get = lambda key: []
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, (set, frozenset, list)) else str(r)
        finally:
            if saved is not None:
                mod._skills_cfg_get = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
