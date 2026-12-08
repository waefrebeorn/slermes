"""twin for agent/curator.py:set_paused."""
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
    PY_MODULE = "agent/curator.py"
    PY_FN = "set_paused"
    C_FN = "set_paused"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_state = None
        saved_save = None
        mod = self._mod
        try:
            saved_state = getattr(mod, "load_state", None)
            saved_save = getattr(mod, "save_state", None)
            if saved_state is not None:
                mod.load_state = lambda: {}
            if saved_save is not None:
                mod.save_state = lambda state: None
            r = self._fn(fx.get("paused") if "paused" in fx else True)
            return "returned" if r is None else "value"
        finally:
            if saved_state is not None:
                mod.load_state = saved_state
            if saved_save is not None:
                mod.save_state = saved_save

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
