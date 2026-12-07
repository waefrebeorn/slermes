"""twin for agent/chat_completion_helpers.py:_provider_preferences_for_agent."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_provider_preferences_for_agent"
    C_FN = "_provider_preferences_for_agent"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(providers_allowed=None, providers_ignored=None, providers_order=None, provider_sort=None, provider_require_parameters=True, provider_data_collection="allow", model="m1")
        r = self._fn(agent)
        return "keys:%d" % len(r) if isinstance(r, dict) else str(type(r).__name__)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
