"""twin for gateway/config.py:_getenv_str."""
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
    PY_MODULE = "gateway/config.py"
    PY_FN = "_getenv_str"
    C_FN = "_getenv_str"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_getenv", None)
        try:
            if saved is not None:
                mod._getenv = lambda name, default="": None
            return str(self._fn(fx.get("name") or "X_NOT_SET", fx.get("default") or "dflt"))
        finally:
            if saved is not None:
                mod._getenv = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
