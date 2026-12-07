"""twin for agent/context_compressor.py:_ensure_last_n_user_messages_in_tail."""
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
    PY_FN = "_ensure_last_n_user_messages_in_tail"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R._real_user_indices_desc = lambda messages, head_end: list(fx.get("user_indices") or [])
        R._ensure_last_user_message_in_tail = lambda messages, cut_idx, head_end: int(fx.get("single_result"))
        return str(R._ensure_last_n_user_messages_in_tail(list(fx.get("messages") or []), int(fx.get("cut_idx") or 0), int(fx.get("head_end") or 0), int(fx.get("n") or 0)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
