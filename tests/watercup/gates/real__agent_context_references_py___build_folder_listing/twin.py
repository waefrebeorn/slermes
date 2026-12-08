"""twin for agent/context_references.py:_build_folder_listing."""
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
    PY_FN = "_build_folder_listing"
    C_FN = "_build_folder_listing"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = Path(tempfile.mkdtemp())
        try:
            r = self._fn(_td, _td)
            return str(r)[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
