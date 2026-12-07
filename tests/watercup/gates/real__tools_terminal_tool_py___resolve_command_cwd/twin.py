"""twin for tools/terminal_tool.py:_resolve_command_cwd."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_resolve_command_cwd"
    C_FN = "_resolve_command_cwd"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        target = Path(tempfile.mkdtemp()) / "sub"
        r = self._fn(workdir=str(target), default_cwd="d")
        return str(Path(r).name) if r else "None"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
