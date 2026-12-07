"""twin for agent/moa_loop.py:_merge_slot_extra_body."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_merge_slot_extra_body"
    C_FN = "_merge_slot_extra_body"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("slot_extra_body") or {"a": 1}, fx.get("caller_extra_body") or {"a": 2, "b": 3})
        return json.dumps(r, sort_keys=True) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
