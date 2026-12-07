"""twin for agent/context_compressor.py:_prune_old_tool_results."""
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
    PY_FN = "_prune_old_tool_results"
    C_FN = "_prune_old_tool_results"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        obj._prune_boundary = lambda result, count, tokens=None: int(fx.get("boundary") or len(result))
        obj._spared_pending_tool_round = lambda result: None
        result, count = obj._prune_old_tool_results(msgs, int(fx.get("protect_tail_count") or 1))
        return "%d|%d" % (len(result), count)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
