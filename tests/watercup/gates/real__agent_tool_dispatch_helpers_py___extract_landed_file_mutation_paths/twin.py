"""twin for agent/tool_dispatch_helpers.py:_extract_landed_file_mutation_paths."""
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
    PY_FN = "_extract_landed_file_mutation_paths"
    C_FN = "_extract_landed_file_mutation_paths"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("tool_name") or "write_file", fx.get("args") or {}, fx.get("result") or ""))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
