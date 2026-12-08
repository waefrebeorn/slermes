"""twin for hermes_cli/config.py:_secure_file."""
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
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_secure_file"
    C_FN = "_secure_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_m = getattr(mod, "is_managed", None)
        saved_c = getattr(mod, "_container_or_chmod_skipped", None)
        try:
            if saved_m is not None:
                mod.is_managed = lambda: False
            if saved_c is not None:
                mod._container_or_chmod_skipped = lambda: True
            r = self._fn(fx.get("path") or "nope-missing")
            return "returned" if r is None else "value"
        finally:
            if saved_m is not None:
                mod.is_managed = saved_m
            if saved_c is not None:
                mod._container_or_chmod_skipped = saved_c

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
