"""twin for gateway/pairing.py:_adapter_platform_name."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "_adapter_platform_name"
    C_FN = "_adapter_platform_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        adapter = types.SimpleNamespace(platform=types.SimpleNamespace(value="Telegram"), name="x")
        return str(self._fn(adapter))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
