"""twin for agent/prompt_builder.py:hud_surface_note."""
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
    PY_FN = "hud_surface_note"
    C_FN = "hud_surface_note"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(None)
        return "empty" if r == "" else "value:%s" % str(r)[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
