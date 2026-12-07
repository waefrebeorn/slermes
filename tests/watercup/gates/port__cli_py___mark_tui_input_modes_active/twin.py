"""twin for cli.py:_mark_tui_input_modes_active."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_mark_tui_input_modes_active"
    C_FN = "_mark_tui_input_modes_active"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_flag = getattr(mod, "_tui_input_modes_active", None)
        try:
            if hasattr(mod, "_tui_input_modes_active"):
                mod._tui_input_modes_active = False
            self._fn()
            return str(getattr(mod, "_tui_input_modes_active", "?"))
        finally:
            if hasattr(mod, "_tui_input_modes_active"):
                mod._tui_input_modes_active = saved_flag

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
