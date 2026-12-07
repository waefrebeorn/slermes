"""twin for agent/context_compressor.py:_strip_context_summary_handoff_message."""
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
    PY_FN = "_strip_context_summary_handoff_message"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        stub = types.SimpleNamespace(_strip_context_summary_handoff_message=lambda m: fx.get("stripped"))
        saved = mod._turns
        try:
            mod._turns = stub
            return _Sub._strip_context_summary_handoff_message(fx.get("message")) or ""
        finally:
            mod._turns = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
