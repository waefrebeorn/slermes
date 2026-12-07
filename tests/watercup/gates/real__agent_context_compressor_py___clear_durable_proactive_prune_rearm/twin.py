"""twin for agent/context_compressor.py:_clear_durable_proactive_prune_rearm."""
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
    PY_FN = "_clear_durable_proactive_prune_rearm"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        seen = {}
        def _write(op, label, payload):
            seen.update(op=op, label=label, payload=payload)
        R._durable_write = _write
        R._clear_durable_proactive_prune_rearm()
        return "%s|%s" % (seen.get("op"), seen.get("label"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
