"""twin for agent/conversation_compression.py:_release_compression_admission."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_release_compression_admission"
    C_FN = "_release_compression_admission"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._compress_admitted_count
        try:
            mod._compress_admitted_count = int(fx.get("before") or 0)
            self._fn()
            return str(mod._compress_admitted_count)
        finally:
            mod._compress_admitted_count = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
