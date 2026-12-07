"""twin for agent/context_compressor.py:_ground_historical_task_snapshot."""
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
    PY_FN = "_ground_historical_task_snapshot"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        _Sub._latest_user_task_snapshot = classmethod(lambda cls, messages: fx.get("snapshot"))
        return _Sub._ground_historical_task_snapshot(fx.get("summary") or "", [])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
