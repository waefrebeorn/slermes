"""twin for agent/prompt_builder.py:_read_text_with_timeout."""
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
    PY_FN = "_read_text_with_timeout"
    C_FN = "_read_text_with_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        missing = Path(tempfile.mkdtemp()) / "nope.txt"
        try:
            r = self._fn(missing)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        return "None" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
