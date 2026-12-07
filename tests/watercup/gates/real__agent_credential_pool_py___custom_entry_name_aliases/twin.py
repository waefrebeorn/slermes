"""twin for agent/credential_pool.py:_custom_entry_name_aliases."""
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
    PY_FN = "_custom_entry_name_aliases"
    C_FN = "_custom_entry_name_aliases"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("norm_name") or "", fx.get("entry") or {})
        return ",".join(sorted(str(x) for x in r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
