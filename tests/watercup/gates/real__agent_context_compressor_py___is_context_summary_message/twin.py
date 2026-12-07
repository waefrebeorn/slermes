"""twin for agent/context_compressor.py:_is_context_summary_message."""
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
    PY_FN = "_is_context_summary_message"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.SimpleNamespace(_is_context_summary_message=lambda m: bool(fx.get("is_summary")) and isinstance(m, dict))
        saved = mod._turns
        try:
            mod._turns = stub
            return "1" if mod.ContextCompressor._is_context_summary_message(fx.get("message")) else "0"
        finally:
            mod._turns = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
