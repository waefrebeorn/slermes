"""twin for agent/chat_completion_helpers.py:_record_interrupted_provider_wait."""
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
    PY_FN = "_record_interrupted_provider_wait"
    C_FN = "_record_interrupted_provider_wait"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_consecutive_stale_streams=0)
        r = self._fn(agent, float(fx.get("elapsed") or 5), response_started=bool(fx.get("response_started", False)))
        return "%s|%s" % (r, agent._consecutive_stale_streams)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
