"""twin for agent/chat_completion_helpers.py:_provider_error_body."""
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
    PY_FN = "_provider_error_body"
    C_FN = "_provider_error_body"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("payload") or {"message": "oops"}, fx.get("status_code") or 429)
        err = r.get("error") if isinstance(r, dict) else None
        return str(err.get("message")) if isinstance(err, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
