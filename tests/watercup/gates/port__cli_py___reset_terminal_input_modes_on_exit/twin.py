"""twin for cli.py:_reset_terminal_input_modes_on_exit."""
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
    PY_FN = "_reset_terminal_input_modes_on_exit"
    C_FN = "_reset_terminal_input_modes_on_exit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_flag = getattr(mod, "_tui_input_modes_active", None)
        try:
            if hasattr(mod, "_tui_input_modes_active"):
                mod._tui_input_modes_active = False
            r = self._fn()
            return "returned" if r is None else str(r)[:40]
        finally:
            if hasattr(mod, "_tui_input_modes_active"):
                mod._tui_input_modes_active = saved_flag

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
