"""twin for agent/credential_pool.py:from_dict."""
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
    PY_FN = "from_dict"
    C_FN = "from_dict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = self._mod.PooledCredential.from_dict(fx.get("provider") or "testprov", fx.get("payload") or {})
        return "%s|%s" % (entry.id, (entry.extra or {}).get("custom_key"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
