"""twin for agent/relay_runtime.py:__init__."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "__init__"
    C_FN = "RelayRuntime.__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        relay_stub = types.SimpleNamespace(marker="relay-stub")
        rt = self._mod.RelayRuntime(relay=relay_stub, profile_key=fx.get("profile_key") or "prof1")
        return "%s|%s|%s" % (rt.profile_key, rt.relay is relay_stub, len(rt._sessions))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
