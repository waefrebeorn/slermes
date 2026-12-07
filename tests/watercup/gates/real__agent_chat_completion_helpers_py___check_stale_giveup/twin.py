"""twin for agent/chat_completion_helpers.py:_check_stale_giveup."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_check_stale_giveup"
    C_FN = "_check_stale_giveup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_giveup = getattr(mod, "stale_giveup", None)
        agent = types.SimpleNamespace(_consecutive_stale_streams=5)
        try:
            if saved_giveup is not None:
                mod.stale_giveup = lambda: 3
            try:
                self._fn(agent)
                return "returned"
            except RuntimeError:
                return "raised"
        finally:
            if saved_giveup is not None:
                mod.stale_giveup = saved_giveup

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
