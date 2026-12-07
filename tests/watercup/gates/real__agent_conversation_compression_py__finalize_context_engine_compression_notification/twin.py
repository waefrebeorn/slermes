"""twin for agent/conversation_compression.py:finalize_context_engine_compression_notification."""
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
    PY_FN = "finalize_context_engine_compression_notification"
    C_FN = "finalize_context_engine_compression_notification"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        setattr(agent, self._mod._PENDING_CONTEXT_ENGINE_NOTIFICATION, lambda: True)
        r = self._fn(agent, committed=False)
        pending_after = getattr(agent, self._mod._PENDING_CONTEXT_ENGINE_NOTIFICATION, None)
        return "%s" % r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
