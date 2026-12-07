"""twin for agent/context_compressor.py:_warn_reclamation_no_op."""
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
    PY_FN = "_warn_reclamation_no_op"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.threshold_tokens = fx.get("threshold_tokens") or 0
        R._proactive_prune_rearm_tokens = fx.get("rearm") or 0
        R._billed_basis_over_threshold = lambda toks: bool(fx.get("over_threshold"))
        if fx.get("is_dup"):
            R._last_reclaim_block_warn = (fx.get("reason"), fx.get("rearm"))
        else:
            R._last_reclaim_block_warn = None
        R._warn_reclamation_no_op(fx.get("reason") or "", fx.get("current_tokens"))
        w = R._last_reclaim_block_warn
        if w is None:
            return "none"
        if fx.get("is_dup"):
            return "dup"
        return "%s|%s" % (w[0], w[1])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
