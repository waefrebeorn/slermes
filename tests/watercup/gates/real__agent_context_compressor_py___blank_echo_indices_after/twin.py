"""twin for agent/context_compressor.py:_blank_echo_indices_after."""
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
    PY_FN = "_blank_echo_indices_after"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        flags = list(fx.get("blank_flags") or [])
        _Sub._is_blank_user_turn = classmethod(lambda cls, m: bool(flags[m.get("i")]) if isinstance(m, dict) and m.get("i") is not None else False)
        msgs = [{"i": i, "role": r} for i, r in enumerate(fx.get("roles") or [])]
        r = _Sub._blank_echo_indices_after(msgs, int(fx.get("user_idx") or 0))
        return ",".join(str(i) for i in sorted(r)) if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
