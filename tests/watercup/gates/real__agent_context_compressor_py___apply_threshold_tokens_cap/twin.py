"""twin for agent/context_compressor.py:_apply_threshold_tokens_cap."""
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
    PY_FN = "_apply_threshold_tokens_cap"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.context_length = int(fx.get("context_length") or 0)
        R.threshold_tokens = int(fx.get("threshold") or 0)
        R._effective_threshold_cap = lambda ctx: (int(fx["cap"]) if fx.get("has_cap") else None)
        R._aux_context_ceiling = fx.get("aux_ceiling") if fx.get("has_cap") else None
        R._apply_threshold_tokens_cap()
        return str(R.threshold_tokens)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
