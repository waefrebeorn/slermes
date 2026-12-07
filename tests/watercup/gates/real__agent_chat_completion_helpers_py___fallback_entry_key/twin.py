"""twin for agent/chat_completion_helpers.py:_fallback_entry_key."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_fallback_entry_key"
    C_FN = "_fallback_entry_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("fb") or {"provider": " Nous ", "model": " M1 ", "base_url": "https://x/"})
        return "|".join(str(x) for x in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
