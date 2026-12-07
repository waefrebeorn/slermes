"""twin for agent/context_compressor.py:_load_ineffective_compression_count."""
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
    PY_FN = "_load_ineffective_compression_count"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        seen = {}
        def _fake_load(attr, op, label, typ=None, default=None, *a, **kw):
            seen.update(attr=attr, op=op, label=label)
            setattr(R, attr, fx.get("value"))
        R._load_durable = _fake_load
        R._load_ineffective_compression_count()
        return "%s|%s|%s|%s" % (seen.get("attr"), seen.get("op"), seen.get("label"), R._ineffective_compression_count)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
