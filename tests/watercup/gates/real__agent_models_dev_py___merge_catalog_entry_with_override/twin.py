"""twin for agent/models_dev.py:_merge_catalog_entry_with_override."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_merge_catalog_entry_with_override"
    C_FN = "_merge_catalog_entry_with_override"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        raw = fx.get("raw") or {"limit": {"context": 100, "output": 9}}
        r = self._fn(raw, fx.get("override") or {"context_window": 200})
        lim = r.get("limit") if isinstance(r, dict) else {}
        return "%s|%s" % (lim.get("context"), lim.get("output"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
