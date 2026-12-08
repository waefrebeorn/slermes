"""twin for tools/file_tools.py:_handle_read_file."""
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
    PY_FN = "_handle_read_file"
    C_FN = "_handle_read_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        d = Path(tempfile.mkdtemp(prefix="ve-ft-"))
        f = d / "x.txt"
        f.write_text("hello\nworld\n", encoding="utf-8")
        r = self._fn({"path": str(f), "offset": 1, "limit": 1})
        data = json.loads(r)
        return str(data.get("content", ""))[:40]


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
