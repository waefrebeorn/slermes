"""twin for tools/file_tools.py:search_tool."""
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
    PY_FN = "search_tool"
    C_FN = "search_tool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _Res:
            matches = []
            total_count = 1
            def __getattr__(self, name):
                return None
            def to_dict(self, densify=False):
                return {"total_count": 1, "matches": [{"path": "a.txt", "content": "hello"}]}
        class _Ops:
            def search(self, **kw):
                return _Res()
            def __getattr__(self, name):
                return lambda *a, **k: None
        self._mod._get_file_ops = lambda task_id="default": _Ops()
        d = Path(tempfile.mkdtemp(prefix="ve-search2-"))
        (d / "a.txt").write_text("hello\n", encoding="utf-8")
        r = self._fn("hello", path=str(d))
        return str("hello" in str(r))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
