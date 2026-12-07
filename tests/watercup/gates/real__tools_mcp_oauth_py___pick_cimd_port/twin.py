"""twin for tools/mcp/oauth.py:_pick_cimd_port."""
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
    PY_FN = "_pick_cimd_port"
    C_FN = "_pick_cimd_port"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_bind_reserved", None)
        try:
            if saved is not None:
                mod._bind_reserved = lambda port: None
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod._bind_reserved = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
