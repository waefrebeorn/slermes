"""twin for tools/mcp/oauth.py:_is_interactive."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/oauth.py"
    PY_FN = "_is_interactive"
    C_FN = "_is_interactive"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        var = getattr(mod, "_oauth_interactive_enabled", None)
        token = var.set(False) if var is not None else None
        try:
            return str(self._fn())
        finally:
            if var is not None and token is not None:
                var.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
