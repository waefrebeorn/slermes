"""twin for tools/file_tools.py:_record_not_found."""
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
    PY_FN = "_record_not_found"
    C_FN = "_record_not_found"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._fn("read", "zz-nonexistent-path-xyz", "default", '{"error": "nf"}')
        return str(self._mod._check_not_found_cache("read", "zz-nonexistent-path-xyz", "default"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
