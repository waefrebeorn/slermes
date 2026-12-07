"""twin for tools/mcp/oauth.py:_raise_if_non_interactive."""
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
    PY_FN = "_raise_if_non_interactive"
    C_FN = "_raise_if_non_interactive"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_is_interactive", None)
        try:
            if saved is not None:
                mod._is_interactive = lambda: False
            try:
                r = self._fn(fx.get("lead") or "Lead.")
                return "returned" if r is None else "value"
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod._is_interactive = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
