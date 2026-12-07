"""twin for agent/auxiliary_client.py:_run_protected_sync_provider_call."""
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
    PY_FN = "_run_protected_sync_provider_call"
    C_FN = "auxc_run_protected_sync_provider_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        seen = []
        def _fn(kwargs):
            seen.append(1 if mod._aux_interrupt_protected() else 0)
            return 7
        saved_active = getattr(mod._aux_interrupt_protection, "active", False)
        saved_check = getattr(mod._aux_interrupt_protection, "cancel_check", None)
        try:
            mod._aux_interrupt_protection.active = bool(fx.get("protected"))
            mod._aux_interrupt_protection.cancel_check = (lambda: False) if fx.get("protected") else None
            rc = self._fn(_fn, {})
            after = 1 if mod._aux_interrupt_protected() else 0
            return "%s:%d:%d" % (rc, seen[0] if seen else 0, after)
        finally:
            mod._aux_interrupt_protection.active = saved_active
            mod._aux_interrupt_protection.cancel_check = saved_check

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
