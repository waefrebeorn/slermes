"""twin for hermes_cli/auth.py:_is_terminal_nous_refresh_error."""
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
    PY_FN = "_is_terminal_nous_refresh_error"
    C_FN = "_is_terminal_nous_refresh_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        if not hasattr(self._mod, "_is_terminal_nous_refresh_error"):
            import hermes_cli.auth_nous as _an
            fn = getattr(_an, "_is_terminal_nous_refresh_error", None)
        else:
            fn = self._fn
        if fn is None:
            return "missing"
        return str(fn(fx.get("error_text") or "invalid_grant"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
