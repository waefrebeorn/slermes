"""twin for agent/context_compressor.py:_reset_proactive_prune_rearm."""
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
    PY_FN = "_reset_proactive_prune_rearm"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R._proactive_prune_rearm_tokens = 9
        R._proactive_prune_cold_credit = 4
        R._last_reclaim_block_warn = "x"
        R._reset_proactive_prune_rearm()
        return "%s|%s|%s" % (R._proactive_prune_rearm_tokens, R._proactive_prune_cold_credit, R._last_reclaim_block_warn)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
