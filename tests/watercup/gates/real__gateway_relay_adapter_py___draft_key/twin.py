"""twin for gateway/relay/adapter.py:_draft_key."""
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
    PY_FN = "_draft_key"
    C_FN = "_draft_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        return mod.RelayAdapter._draft_key(fx.get("chat_id") or "", fx.get("metadata"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
