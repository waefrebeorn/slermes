"""twin for agent/context_compressor.py:_augment_summary_lean."""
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
    PY_FN = "_augment_summary_lean"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.tail_mode = fx.get("tail_mode") or "lean"
        saved = mod._build_anchor_index
        try:
            mod._build_anchor_index = lambda turns: fx.get("anchor_text") or ""
            return R._augment_summary_lean(fx.get("summary") or "", [])
        finally:
            mod._build_anchor_index = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
