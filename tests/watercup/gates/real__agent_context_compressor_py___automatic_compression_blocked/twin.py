"""twin for agent/context_compressor.py:_automatic_compression_blocked."""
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
    PY_FN = "_automatic_compression_blocked"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        seq = [bool(fx.get("local_first")), bool(fx.get("local_second"))]
        calls = {"refresh": 0, "local": 0}
        def _local(**kw):
            calls["local"] += 1
            return seq.pop(0) if seq else False
        R._automatic_compression_blocked_locally = _local
        R._refresh_durable_guards = lambda: calls.__setitem__("refresh", calls["refresh"] + 1)
        r = R._automatic_compression_blocked(ignore_cooldown=bool(fx.get("ignore_cooldown")))
        return "%s|%d|%d" % (r, calls["refresh"], calls["local"])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
