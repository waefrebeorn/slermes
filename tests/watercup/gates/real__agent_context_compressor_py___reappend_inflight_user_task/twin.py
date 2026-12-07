"""twin for agent/context_compressor.py:_reappend_inflight_user_task."""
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
    PY_FN = "_reappend_inflight_user_task"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.quiet_mode = True
        _Sub._is_context_summary_message = classmethod(lambda cls, m: bool(m.get("is_summary")) if isinstance(m, dict) else False)
        r = R._reappend_inflight_user_task([dict(m) for m in (fx.get("compressed") or [])], fx.get("inflight"))
        return "|".join(str(m.get("content")) for m in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
