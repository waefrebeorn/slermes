"""twin for agent/agent_runtime_helpers.py:blank_cache_policy_stub."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "blank_cache_policy_stub"
    C_FN = "blank_cache_policy_stub"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(cache_disabled=bool(fx.get("cache_disabled", True)))
        return "%s|%s|%s" % (getattr(r, "provider", "?"), getattr(r, "model", "?"), getattr(r, "_cache_disabled", "?"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
