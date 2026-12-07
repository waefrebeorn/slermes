"""twin for agent/skill_utils.py:iter_skill_index_files."""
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
    PY_FN = "iter_skill_index_files"
    C_FN = "iter_skill_index_files"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = list(self._fn(Path(tempfile.mkdtemp()), "SKILL.md"))
        return "count:%d" % len(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
