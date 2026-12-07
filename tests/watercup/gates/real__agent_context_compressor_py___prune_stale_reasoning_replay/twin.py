"""twin for agent/context_compressor.py:_prune_stale_reasoning_replay."""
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
    PY_FN = "_prune_stale_reasoning_replay"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_idx = mod._last_index_with_role
        saved_drop = mod.drop_shadowed_checkpoints
        try:
            mod._last_index_with_role = lambda messages, role: int(fx.get("last_user_idx"))
            mod.drop_shadowed_checkpoints = lambda messages, key, before=None: list(range(int(fx.get("pruned_count") or 0)))
            return str(self._fn(list(fx.get("messages") or [])))
        finally:
            mod._last_index_with_role = saved_idx
            mod.drop_shadowed_checkpoints = saved_drop

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
