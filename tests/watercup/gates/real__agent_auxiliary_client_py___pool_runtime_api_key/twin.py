"""twin for agent/auxiliary_client.py:_pool_runtime_api_key."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_pool_runtime_api_key"
    C_FN = "*auxc_pool_runtime_api_key_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        e = fx.get("entry")
        entry = types.SimpleNamespace(**e) if isinstance(e, dict) else None
        return self._fn(entry)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
