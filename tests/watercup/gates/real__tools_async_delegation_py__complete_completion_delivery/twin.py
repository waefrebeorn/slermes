"""twin for agent/subagents/background.py:complete_completion_delivery."""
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
    PY_MODULE = "agent/subagents/background.py"
    PY_FN = "complete_completion_delivery"
    C_FN = "complete_completion_delivery"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _fake = types.SimpleNamespace(
            claim=lambda did, cid: True,
            ack=lambda did, cid: True,
            drop=lambda did, cid: True,
            release=lambda did, cid: True,
            read=lambda did: None)
        mod = self._mod
        saved_wl = getattr(mod, "worker_ledger", None)
        try:
            if saved_wl is not None:
                mod.worker_ledger = lambda: _fake
            try:
                r = self._fn(fx.get("delegation_id") or "d1", fx.get("claim_id") or "c1")
                return str(r)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_wl is not None:
                mod.worker_ledger = saved_wl

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
