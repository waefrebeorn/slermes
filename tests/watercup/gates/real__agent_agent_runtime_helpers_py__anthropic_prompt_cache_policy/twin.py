"""twin for agent/agent_runtime_helpers.py:anthropic_prompt_cache_policy."""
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
    PY_FN = "anthropic_prompt_cache_policy"
    C_FN = "anthropic_prompt_cache_policy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(provider="", base_url="", api_mode="", model="", _cache_disabled=bool(fx.get("cache_disabled", True)))
        r = self._fn(agent)
        return "|".join(str(x) for x in r) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
