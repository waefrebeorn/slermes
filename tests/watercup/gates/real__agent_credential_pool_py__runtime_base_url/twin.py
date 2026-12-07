"""twin for agent/credential_pool.py:runtime_base_url."""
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
    PY_FN = "runtime_base_url"
    C_FN = "runtime_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = self._mod.PooledCredential(provider=fx.get("provider") or "testprov", id="e1", label="e1", auth_type="api_key", priority=0, source="manual", access_token="tok", base_url=fx.get("base_url"), inference_base_url=fx.get("inference_base_url"))
        r = entry.runtime_base_url
        return "None" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
