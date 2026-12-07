"""twin for agent/prompt_builder.py:clear_skills_system_prompt_cache."""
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
    PY_FN = "clear_skills_system_prompt_cache"
    C_FN = "clear_skills_system_prompt_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn()
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
