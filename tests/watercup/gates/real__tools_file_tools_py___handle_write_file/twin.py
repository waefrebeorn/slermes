"""twin for tools/file_tools.py:_handle_write_file."""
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
    PY_MODULE = "tools/file_tools.py"
    PY_FN = "_handle_write_file"
    C_FN = "_handle_write_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn({"content": "hi"})
        data = json.loads(r)
        return str(data.get("error", ""))[:50]


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
