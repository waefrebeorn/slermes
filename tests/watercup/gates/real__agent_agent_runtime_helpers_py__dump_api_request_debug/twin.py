"""twin for agent/agent_runtime_helpers.py:dump_api_request_debug."""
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
    PY_FN = "dump_api_request_debug"
    C_FN = "dump_api_request_debug"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(api_mode="chat_completions", client=None)
        try:
            r = self._fn(agent, fx.get("api_kwargs") or {"model": "m1"}, reason="test")
            return "ok:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
