"""twin for agent/context_compressor.py:stamp_db_persisted_markers."""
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
    PY_FN = "stamp_db_persisted_markers"
    C_FN = "stamp_db_persisted_markers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        self._fn(msgs)
        return str(sum(1 for m in msgs if m.get("_db_persisted") is True))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
