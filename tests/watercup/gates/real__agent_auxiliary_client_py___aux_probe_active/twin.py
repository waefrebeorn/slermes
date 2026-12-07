"""twin for agent/auxiliary_client.py:_aux_probe_active."""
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
    PY_FN = "_aux_probe_active"
    C_FN = "aux_probe_active"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        before = 1 if self._fn() else 0
        with mod.aux_probe_mode():
            inside = 1 if self._fn() else 0
        after = 1 if self._fn() else 0
        return "%d:%d:%d" % (before, inside, after)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
