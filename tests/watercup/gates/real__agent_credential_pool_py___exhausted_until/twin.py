"""twin for agent/credential_pool.py:_exhausted_until."""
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
    PY_FN = "_exhausted_until"
    C_FN = "_exhausted_until"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = self._mod.PooledCredential(provider="testprov", id="e1", label="e1", auth_type="api_key", priority=0, source="manual", access_token="tok", last_status=fx.get("last_status"), last_status_at=fx.get("last_status_at"), last_error_reset_at=fx.get("last_error_reset_at"), last_error_code=fx.get("last_error_code"))
        r = self._fn(entry)
        return "None" if r is None else str(int(r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
