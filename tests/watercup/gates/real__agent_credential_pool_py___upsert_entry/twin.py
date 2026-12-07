"""twin for agent/credential_pool.py:_upsert_entry."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_upsert_entry"
    C_FN = "_upsert_entry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entries = []
        payload = dict(fx.get("payload") or {})
        r = self._fn(entries, fx.get("provider") or "testprov", fx.get("source") or "manual", payload)
        return "%s|%d" % (r, len(entries))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
