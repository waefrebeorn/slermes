"""twin for agent/prompt_builder.py:_build_snapshot_entry."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/prompt_builder.py"
    PY_FN = "_build_snapshot_entry"
    C_FN = "_build_snapshot_entry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        skills_dir = Path(tempfile.mkdtemp())
        skill_file = skills_dir / "cat" / "s1" / "SKILL.md"
        r = self._fn(skill_file, skills_dir, {"name": "s1"}, "desc")
        return str(r.get("category")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
