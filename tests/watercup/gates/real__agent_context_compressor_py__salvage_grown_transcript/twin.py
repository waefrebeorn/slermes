"""twin for agent/context_compressor.py:salvage_grown_transcript."""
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
    PY_FN = "salvage_grown_transcript"
    C_FN = "salvage_grown_transcript"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn([dict(m) for m in (fx.get("original") or [])], [dict(m) for m in (fx.get("candidate") or [])])
        return "None" if r is None else str(len(r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
