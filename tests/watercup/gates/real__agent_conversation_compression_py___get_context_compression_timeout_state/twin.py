"""twin for agent/conversation_compression.py:_get_context_compression_timeout_state."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_get_context_compression_timeout_state"
    C_FN = "_get_context_compression_timeout_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        r = self._fn(agent, create=bool(fx.get("create")))
        if r is None:
            return "None"
        lock, state = r
        return "%s|%s" % (lock is not None, state is not None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
