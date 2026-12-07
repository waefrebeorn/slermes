"""twin for agent/agent_runtime_helpers.py:plan_cache_sections_for_destination."""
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
    PY_FN = "plan_cache_sections_for_destination"
    C_FN = "plan_cache_sections_for_destination"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = fx.get("messages") or [{"role": "system", "content": "s"}, {"role": "user", "content": "hi"}]
        r = self._fn(msgs, None, provider="", base_url="", api_mode="", model="", cache_disabled=True)
        return "%d|%d" % (len(r[0]), len(r[1])) if isinstance(r, tuple) else str(type(r).__name__)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
