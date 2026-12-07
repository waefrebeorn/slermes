"""twin for agent/context_compressor.py:classify_summary_content."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "classify_summary_content"
    C_FN = "classify_summary_content"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = self._mod.ContextCompressor
        r = cls.classify_summary_content(fx.get("content"))
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
