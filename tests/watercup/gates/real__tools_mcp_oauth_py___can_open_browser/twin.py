"""twin for tools/mcp/oauth.py:_can_open_browser."""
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
    PY_FN = "_can_open_browser"
    C_FN = "_can_open_browser"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = {}
        for _k in ("SSH_CLIENT", "SSH_TTY"):
            if _k in os.environ:
                saved[_k] = os.environ.pop(_k)
        try:
            return str(self._fn())
        finally:
            os.environ.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
