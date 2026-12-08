"""twin for agent/context_references.py:_strip_trailing_punctuation."""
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
    PY_FN = "_strip_trailing_punctuation"
    C_FN = "_strip_trailing_punctuation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("value") or "see @file:x.py)"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
