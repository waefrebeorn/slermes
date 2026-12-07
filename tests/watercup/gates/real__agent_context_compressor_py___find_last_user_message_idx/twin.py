"""twin for agent/context_compressor.py:_find_last_user_message_idx."""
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
    PY_FN = "_find_last_user_message_idx"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        flags = list(fx.get("real_flags") or [])
        R._is_real_user_turn = staticmethod(lambda m: bool(flags[m.get("i")]) if isinstance(m, dict) and m.get("i") is not None else False)
        msgs = [{"i": i} for i in range(len(flags))]
        return str(R._find_last_user_message_idx(msgs, int(fx.get("head_end") or 0)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
