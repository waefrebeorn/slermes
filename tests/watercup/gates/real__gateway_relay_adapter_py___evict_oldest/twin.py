"""twin for gateway/relay/adapter.py:_evict_oldest."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_evict_oldest"
    C_FN = "_evict_oldest"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        d = {k: 1 for k in (fx.get("keys") or [])}
        cap = fx.get("cap")
        mod.RelayAdapter._evict_oldest(d, cap)
        return ",".join(d.keys())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
