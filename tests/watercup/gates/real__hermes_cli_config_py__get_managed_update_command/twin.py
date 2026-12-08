"""twin for hermes_cli/config.py:get_managed_update_command."""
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
    PY_FN = "get_managed_update_command"
    C_FN = "get_managed_update_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "get_managed_system", None)
        try:
            if saved is not None:
                mod.get_managed_system = lambda: None
            return "None" if self._fn() is None else "value"
        finally:
            if saved is not None:
                mod.get_managed_system = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
