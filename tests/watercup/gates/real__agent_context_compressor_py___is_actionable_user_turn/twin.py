"""twin for agent/context_compressor.py:_is_actionable_user_turn."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_is_actionable_user_turn"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        stub = types.SimpleNamespace(_is_actionable_user_turn=lambda m: bool(fx.get("is_actionable")))
        saved = mod._turns
        try:
            mod._turns = stub
            return "1" if _Sub._is_actionable_user_turn(fx.get("message")) else "0"
        finally:
            mod._turns = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
