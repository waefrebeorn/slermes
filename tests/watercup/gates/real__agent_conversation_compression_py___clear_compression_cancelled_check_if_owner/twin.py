"""twin for agent/conversation_compression.py:_clear_compression_cancelled_check_if_owner."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_clear_compression_cancelled_check_if_owner"
    C_FN = "_clear_compression_cancelled_check_if_owner"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        comp = types.SimpleNamespace(_compression_cancelled_check=lambda: True, _compression_cancelled_check_owner=fx.get("owner"))
        r = self._fn(comp, int(fx.get("generation") or 0))
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
