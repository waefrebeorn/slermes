"""twin for tools/file_tools.py:_file_ops_uses_host_paths."""
import importlib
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
    PY_FN = "_file_ops_uses_host_paths"
    C_FN = "_file_ops_uses_host_paths"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(types.SimpleNamespace(env=None)))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
