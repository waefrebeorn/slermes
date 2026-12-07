"""twin for agent/anthropic_credentials.py:_getenv."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/anthropic_credentials.py"
    PY_FN = "_getenv"
    C_FN = "_getenv"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_get_secret", None)
        try:
            if saved is not None:
                mod._get_secret = lambda name, default="": None
            return str(self._fn(fx.get("name") or "NOPE_XYZ", fx.get("default") or "dflt"))
        finally:
            if saved is not None:
                mod._get_secret = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
