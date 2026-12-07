"""twin for agent/conversation_compression.py:_queue_context_engine_compression_notification."""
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
    PY_FN = "_queue_context_engine_compression_notification"
    C_FN = "_queue_context_engine_compression_notification"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        self._fn(agent, new_session_id="n1", old_session_id="o1")
        pending = getattr(agent, self._mod._PENDING_CONTEXT_ENGINE_NOTIFICATION, None)
        try:
            self._fn(agent, new_session_id="n2", old_session_id="o2")
            second = "queued"
        except RuntimeError:
            second = "raise:RuntimeError"
        return "%s|%s" % ("callable" if callable(pending) else "none", second)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
