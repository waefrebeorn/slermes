"""twin for agent/auxiliary_client.py:aux_interrupt_protection."""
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
    PY_FN = "aux_interrupt_protection"
    C_FN = "auxc_aux_interrupt_protected_inc"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        saved = getattr(mod._aux_interrupt_protection, "active", False)
        try:
            mod._aux_interrupt_protection.active = False
            before = 1 if mod._aux_interrupt_protected() else 0
            with self._fn():
                inside = 1 if mod._aux_interrupt_protected() else 0
            after = 1 if mod._aux_interrupt_protected() else 0
            return "%d:%d:%d" % (before, inside, after)
        finally:
            mod._aux_interrupt_protection.active = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
