"""twin for agent/auxiliary_client.py:_aux_progress_active."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_aux_progress_active"
    C_FN = "aux__aux_progress_active"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        saved = getattr(mod._aux_progress, "hook", None)
        try:
            mod._aux_progress.hook = None
            return "1" if self._fn() else "0"
        finally:
            mod._aux_progress.hook = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
