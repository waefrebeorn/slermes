"""twin for tools/file_tools.py:write_file_tool."""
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
    PY_FN = "write_file_tool"
    C_FN = "write_file_tool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        f = Path(tempfile.mkdtemp(prefix="ve-w-")) / "y.txt"
        r = self._fn(str(f), "new\n")
        data = json.loads(r)
        return "%s:%s" % (f.read_text(encoding="utf-8").strip(), data.get("success"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
