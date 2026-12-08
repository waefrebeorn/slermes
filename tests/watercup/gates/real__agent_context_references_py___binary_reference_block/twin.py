"""twin for agent/context_references.py:_binary_reference_block."""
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
    PY_FN = "_binary_reference_block"
    C_FN = "_binary_reference_block"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        ref = types.SimpleNamespace(raw="x.bin", kind="file")
        try:
            r = self._fn(ref, Path(fx.get("path") or "x.bin"))
            return str(r)[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
