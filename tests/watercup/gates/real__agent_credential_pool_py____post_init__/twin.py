"""twin for agent/credential_pool.py:__post_init__."""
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
    PY_FN = "__post_init__"
    C_FN = "__post_init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = self._mod.PooledCredential(provider=fx.get("provider") or "testprov", id="e1", label="e1", auth_type=fx.get("auth_type") or "api_key", priority=0, source="manual", access_token="tok", extra=None)
        return "%s|%s" % (isinstance(entry.extra, dict), entry.auth_type)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
