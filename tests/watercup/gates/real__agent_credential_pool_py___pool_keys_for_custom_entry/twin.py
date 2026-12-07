"""twin for agent/credential_pool.py:_pool_keys_for_custom_entry."""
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
    PY_FN = "_pool_keys_for_custom_entry"
    C_FN = "_pool_keys_for_custom_entry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("norm_name") or "", fx.get("entry") or {})
        return ",".join(str(x) for x in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
