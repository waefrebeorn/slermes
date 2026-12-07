"""twin for agent/context_compressor.py:_record_structural_no_op."""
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
    PY_FN = "_record_structural_no_op"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.quiet_mode = True
        R._STRUCTURAL_NO_OP_BACKOFF_SECONDS = fx.get("backoff_seconds")
        import time as _time
        saved_mono = _time.monotonic
        try:
            _time.monotonic = lambda: fx.get("now")
            R._record_structural_no_op("r", fx.get("n_messages"))
            return "%s|%s" % (R._structural_no_op_backoff_until, R._structural_no_op_len)
        finally:
            _time.monotonic = saved_mono

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
