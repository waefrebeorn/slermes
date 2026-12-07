"""twin for agent/auxiliary_client.py:_aux_interrupt_cancel_requested."""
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
    PY_FN = "_aux_interrupt_cancel_requested"
    C_FN = "auxc_capture_aux_cancel_check"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod._aux_interrupt_protection, "cancel_check", None)
        saved_ev = getattr(mod._aux_interrupt_protection, "cancel_event", None)
        def _check():
            if fx.get("raises"):
                raise RuntimeError("boom")
            return bool(fx.get("cancel_result"))
        try:
            mod._aux_interrupt_protection.cancel_check = _check if fx.get("has_check") else None
            mod._aux_interrupt_protection.cancel_event = None
            return "%d:%d" % (1 if fx.get("has_check") else 0, 1 if self._fn() else 0)
        finally:
            mod._aux_interrupt_protection.cancel_check = saved
            mod._aux_interrupt_protection.cancel_event = saved_ev

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
