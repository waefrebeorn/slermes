"""twin for hermes_cli/main.py:_termux_bundled_skills_stamp_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_termux_bundled_skills_stamp_path"
    C_FN = "_termux_bundled_skills_stamp_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.get_hermes_home
        try:
            mod.get_hermes_home = lambda: Path(fx.get("home") or "/home/u/.hermes")
            return str(self._fn()).replace("\\", "/")
        finally:
            mod.get_hermes_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
