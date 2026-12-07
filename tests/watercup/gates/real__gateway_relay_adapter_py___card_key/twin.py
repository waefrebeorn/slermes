"""twin for gateway/relay/adapter.py:_card_key."""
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
    PY_FN = "_card_key"
    C_FN = "_card_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        return mod.RelayAdapter._card_key(fx.get("reply_to"), fx.get("metadata"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
