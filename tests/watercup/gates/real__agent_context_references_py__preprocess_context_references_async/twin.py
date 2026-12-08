"""twin for agent/context_references.py:preprocess_context_references_async."""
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
    PY_FN = "preprocess_context_references_async"
    C_FN = "preprocess_context_references_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = asyncio.run(self._fn(fx.get("message") or "hello"))
            return str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
