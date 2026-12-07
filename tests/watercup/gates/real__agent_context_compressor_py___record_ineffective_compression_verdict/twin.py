"""twin for agent/context_compressor.py:_record_ineffective_compression_verdict."""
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
    PY_FN = "_record_ineffective_compression_verdict"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R._ineffective_compression_count = fx.get("current")
        calls = {"n": 0}
        def _persist():
            calls["n"] += 1
        R._persist_ineffective_compression_count = _persist
        R._record_ineffective_compression_verdict(fx.get("count"))
        return "%s|%d" % (R._ineffective_compression_count, 1 if calls["n"] else 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
