"""twin for agent/prompt_builder.py:_skills_prompt_snapshot_path."""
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
    PY_FN = "_skills_prompt_snapshot_path"
    C_FN = "_skills_prompt_snapshot_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "get_hermes_home", None)
        try:
            if saved is not None:
                mod.get_hermes_home = lambda: Path(tempfile.mkdtemp())
            return str(Path(self._fn()).name)
        finally:
            if saved is not None:
                mod.get_hermes_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
