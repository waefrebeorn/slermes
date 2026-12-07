"""twin for cli.py:_ensure_skill_commands."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_ensure_skill_commands"
    C_FN = "_ensure_skill_commands"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_sc = getattr(mod, "_skill_commands", None)
        sentinel = {"x": 1}
        try:
            mod._skill_commands = sentinel
            r = self._fn()
            return "same" if r is sentinel else "other"
        finally:
            mod._skill_commands = saved_sc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
