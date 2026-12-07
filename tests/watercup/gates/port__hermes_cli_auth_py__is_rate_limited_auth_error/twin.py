"""twin for hermes_cli/auth.py:is_rate_limited_auth_error."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "is_rate_limited_auth_error"
    C_FN = "is_rate_limited_auth_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        code = getattr(mod, "CODEX_RATE_LIMITED_CODE", None) or getattr(mod, "MODEL_RATE_LIMITED_CODE", "rate_limited")
        try:
            err = mod.AuthError("x", code=code)
        except TypeError:
            err = mod.AuthError("x")
            err.code = code
        return str(self._fn(err))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
