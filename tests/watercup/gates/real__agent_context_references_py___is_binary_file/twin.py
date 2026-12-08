"""twin for agent/context_references.py:_is_binary_file."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_references.py"
    PY_FN = "_is_binary_file"
    C_FN = "_is_binary_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = Path(tempfile.mkdtemp()) / "x.txt"
        _td.write_text("hello", encoding="utf-8")
        try:
            r = self._fn(_td)
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
