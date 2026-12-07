"""twin for agent/context_compressor.py:_demote_stale_tail_tools."""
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
    PY_FN = "_demote_stale_tail_tools"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.quiet_mode = True
        R._session_id = fx.get("session_id") or ""
        saved = mod.demote_stale_tail_tools
        try:
            mod.demote_stale_tail_tools = lambda messages, tail_start, sid: (list(fx.get("result") or []), int(fx.get("demoted") or 0))
            r = R._demote_stale_tail_tools(list(fx.get("messages") or []), int(fx.get("tail_start") or 0))
            return str(fx.get("demoted") or 0)
        finally:
            mod.demote_stale_tail_tools = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
