"""twin for agent/context_compressor.py:_ensure_last_assistant_message_in_tail."""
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
    PY_FN = "_ensure_last_assistant_message_in_tail"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.quiet_mode = True
        R._find_last_assistant_message_idx = lambda messages, head_end: int(fx.get("last_asst_idx"))
        R._align_boundary_backward = lambda messages, idx: int(fx.get("aligned"))
        return str(R._ensure_last_assistant_message_in_tail(list(fx.get("messages") or []), int(fx.get("cut_idx") or 0), int(fx.get("head_end") or 0)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
