"""twin for agent/prompt_builder.py:_load_skills_snapshot."""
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
    PY_FN = "_load_skills_snapshot"
    C_FN = "_load_skills_snapshot"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        missing = Path(tempfile.mkdtemp()) / "snapshot.json"
        saved = getattr(mod, "_skills_prompt_snapshot_path", None)
        try:
            if saved is not None:
                mod._skills_prompt_snapshot_path = lambda: missing
            r = self._fn(Path(tempfile.mkdtemp()))
            return "None" if r is None else "value"
        finally:
            if saved is not None:
                mod._skills_prompt_snapshot_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
