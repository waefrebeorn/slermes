"""twin for agent/context_compressor.py:_align_boundary_backward."""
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
    PY_FN = "_align_boundary_backward"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        return str(R._align_boundary_backward(list(fx.get("messages") or []), int(fx.get("idx") or 0)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
