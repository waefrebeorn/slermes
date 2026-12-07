"""twin for hermes_cli/models.py:_custom_endpoint_fingerprint."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_custom_endpoint_fingerprint"
    C_FN = "_custom_endpoint_fingerprint"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("api_key") or "key1", fx.get("api_mode") or "chat", fx.get("headers") or {"b": "2", "a": "1"}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
