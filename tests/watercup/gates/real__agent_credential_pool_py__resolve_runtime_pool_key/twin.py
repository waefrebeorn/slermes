"""twin for agent/credential_pool.py:resolve_runtime_pool_key."""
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
    PY_FN = "resolve_runtime_pool_key"
    C_FN = "resolve_runtime_pool_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return repr(str(self._fn(fx.get("provider"), fx.get("base_url"))))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
