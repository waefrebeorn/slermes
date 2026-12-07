"""twin for agent/context_compressor.py:_transcript_has_real_user_turn."""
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
    PY_FN = "_transcript_has_real_user_turn"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        flags = list(fx.get("synthetic_flags") or [])
        _Sub._is_synthetic_compression_user_turn = classmethod(lambda cls, m: bool(flags[m.get("i")]) if isinstance(m, dict) and m.get("i") is not None else False)
        msgs = []
        for i, m in enumerate(fx.get("messages") or []):
            mm = dict(m)
            mm["i"] = i
            msgs.append(mm)
        return "1" if _Sub._transcript_has_real_user_turn(msgs) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
