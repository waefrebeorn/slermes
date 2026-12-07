"""twin for agent/context_compressor.py:_set_anti_thrash_recovery_deadline."""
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
    PY_FN = "_set_anti_thrash_recovery_deadline"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R._anti_thrash_recovery_deadline = fx.get("current")
        seen = {}
        R._durable_write = lambda op, label, value: seen.update(op=op, label=label, value=value)
        R._set_anti_thrash_recovery_deadline(fx.get("deadline"))
        return "same" if not seen else "%s|%s|%s" % (seen.get("op"), seen.get("label"), seen.get("value"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
