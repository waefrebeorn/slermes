"""twin for agent/context_compressor.py:_find_latest_context_summary."""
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
    PY_FN = "_find_latest_context_summary"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        _Sub._find_context_summaries = classmethod(lambda cls, messages, start, end: [tuple(x) for x in (fx.get("summaries") or [])])
        r = _Sub._find_latest_context_summary(list(fx.get("messages") or []), int(fx.get("start") or 0), int(fx.get("end") or 0))
        return "%s|%s" % (r[0], r[1]) if r[0] is not None else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
