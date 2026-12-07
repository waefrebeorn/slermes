"""twin for agent/prompt_builder.py:_parse_skill_file."""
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
    PY_FN = "_parse_skill_file"
    C_FN = "_parse_skill_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        missing = Path(tempfile.mkdtemp()) / "SKILL.md"
        r = self._fn(missing)
        return "%s|%d|%s" % (r[0], len(r[1]), r[2]) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
