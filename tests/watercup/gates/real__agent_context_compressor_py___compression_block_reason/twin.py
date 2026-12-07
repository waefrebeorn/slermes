"""twin for agent/context_compressor.py:_compression_block_reason."""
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
    PY_FN = "_compression_block_reason"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import time as _time
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R._summary_failure_cooldown_until = float(fx.get("cooldown_until") or 0)
        R._structural_no_op_backoff_until = float(fx.get("backoff_until") or 0)
        R._tripped = lambda: bool(fx.get("tripped"))
        saved = _time.monotonic
        try:
            _time.monotonic = lambda: float(fx.get("now") or 0)
            r = R._compression_block_reason(ignore_cooldown=bool(fx.get("ignore_cooldown")))
            return r if r else "none"
        finally:
            _time.monotonic = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
