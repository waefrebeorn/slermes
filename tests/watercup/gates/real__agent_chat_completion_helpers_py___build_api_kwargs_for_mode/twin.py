"""twin for agent/chat_completion_helpers.py:_build_api_kwargs_for_mode."""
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
    PY_FN = "_build_api_kwargs_for_mode"
    C_FN = "_build_api_kwargs_for_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(api_mode="chat_completions", tools=[], model="m1", provider="p1", base_url="https://x.example", api_key="k", reasoning_config=None, request_overrides={}, ephemeral_reasoning_off=False)
        msgs = fx.get("messages") or [{"role": "user", "content": "hi"}]
        try:
            r = self._fn(agent, msgs)
            return ",".join(sorted(r.keys())) if isinstance(r, dict) else str(type(r).__name__)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
