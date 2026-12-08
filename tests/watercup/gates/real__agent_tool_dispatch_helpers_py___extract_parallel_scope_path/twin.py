"""twin for agent/tool_dispatch_helpers.py:_extract_parallel_scope_path."""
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
    PY_MODULE = "agent/tool_dispatch_helpers.py"
    PY_FN = "_extract_parallel_scope_path"
    C_FN = "_extract_parallel_scope_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("tool_name") or "read_file", fx.get("args") or {}, execution_cwd=Path(fx.get("cwd") or "C:/base"))
        return "None" if r is None else str(r.name)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
