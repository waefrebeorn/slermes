"""twin for agent/context_compressor.py:_refresh_durable_guards."""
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
    PY_FN = "_refresh_durable_guards"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        calls = []
        def _cool(refresh=False):
            calls.append("cooldown")
            raise RuntimeError("boom")
        def _load():
            calls.append("ineffective-count")
        R.get_active_compression_failure_cooldown = _cool
        R._load_ineffective_compression_count = _load
        R._refresh_durable_guards()
        return "|".join(calls)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
