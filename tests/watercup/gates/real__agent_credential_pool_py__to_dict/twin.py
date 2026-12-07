"""twin for agent/credential_pool.py:to_dict."""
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
    PY_FN = "to_dict"
    C_FN = "to_dict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = self._mod.PooledCredential(provider="testprov", id="e1", label="L", auth_type="api_key", priority=2, source="manual", access_token="tok")
        d = entry.to_dict()
        return "%s|%s|%s" % (d.get("id"), d.get("source"), d.get("priority"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
