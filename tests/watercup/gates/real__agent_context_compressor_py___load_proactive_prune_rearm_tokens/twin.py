"""twin for agent/context_compressor.py:_load_proactive_prune_rearm_tokens."""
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
    PY_FN = "_load_proactive_prune_rearm_tokens"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        calls = []
        R._load_durable = lambda attr, op, label, *a, **kw: calls.append(attr)
        R._load_proactive_prune_rearm_tokens()
        return ",".join(calls)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
