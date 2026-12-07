"""twin for agent/skill_utils.py:is_project_root_trusted."""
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
    PY_FN = "is_project_root_trusted"
    C_FN = "is_project_root_trusted"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_project_trusted_dirs_from_config", None)
        try:
            if saved is not None:
                mod._project_trusted_dirs_from_config = lambda: set()
            return str(self._fn(Path(tempfile.mkdtemp())))
        finally:
            if saved is not None:
                mod._project_trusted_dirs_from_config = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
