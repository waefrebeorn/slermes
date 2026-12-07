"""twin for agent/prompt_builder.py:format_steer_marker."""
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
    PY_FN = "format_steer_marker"
    C_FN = "format_steer_marker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("steer_text") or "hello")
        return "lines:%d|%s" % (len(str(r).splitlines()), "hello" in str(r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
