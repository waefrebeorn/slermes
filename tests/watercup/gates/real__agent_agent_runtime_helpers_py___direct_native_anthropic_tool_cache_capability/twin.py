"""twin for agent/agent_runtime_helpers.py:_direct_native_anthropic_tool_cache_capability."""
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
    PY_FN = "_direct_native_anthropic_tool_cache_capability"
    C_FN = "_direct_native_anthropic_tool_cache_capability"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(base_url=fx.get("base_url") or "https://api.anthropic.com", api_mode=fx.get("api_mode") or "anthropic_messages")
        return str(self._fn(agent))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
