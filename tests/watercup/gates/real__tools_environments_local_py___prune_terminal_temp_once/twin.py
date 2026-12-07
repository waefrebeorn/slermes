"""twin for tools/environments/local.py:_prune_terminal_temp_once."""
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
    PY_MODULE = "tools/environments/local.py"
    PY_FN = "_prune_terminal_temp_once"
    C_FN = "_prune_terminal_temp_once"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_terminal_temp_pruned_once", None)
        try:
            mod._terminal_temp_pruned_once = True
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            mod._terminal_temp_pruned_once = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
