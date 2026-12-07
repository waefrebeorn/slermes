"""twin for agent/context_compressor.py:_redact_compaction_text."""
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
    PY_FN = "_redact_compaction_text"
    C_FN = "_redact_compaction_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.redact_derived_text
        try:
            mod.redact_derived_text = lambda t: "R:" + str(t)
            return self._fn(fx.get("text"))
        finally:
            mod.redact_derived_text = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
