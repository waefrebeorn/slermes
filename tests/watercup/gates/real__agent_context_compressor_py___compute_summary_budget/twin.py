"""twin for agent/context_compressor.py:_compute_summary_budget."""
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
    PY_FN = "_compute_summary_budget"
    C_FN = "gw_ctx_summary_budget_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.max_summary_tokens = int(fx.get("max_summary_tokens") or 0)
        saved = mod.estimate_messages_tokens_rough
        try:
            mod.estimate_messages_tokens_rough = lambda turns: int(fx.get("content_tokens") or 0)
            return str(R._compute_summary_budget([]))
        finally:
            mod.estimate_messages_tokens_rough = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
