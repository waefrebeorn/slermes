"""twin for agent/prompt_builder.py:build_context_files_prompt."""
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
    PY_FN = "build_context_files_prompt"
    C_FN = "build_context_files_prompt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(cwd=str(Path(tempfile.mkdtemp())), skip_soul=True)
            return "len:%d" % len(r) if isinstance(r, str) else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
