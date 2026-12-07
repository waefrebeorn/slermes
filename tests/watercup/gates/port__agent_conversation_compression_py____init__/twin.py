"""twin for agent/conversation_compression.py:__init__."""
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
    PY_FN = "__init__"
    C_FN = "CompressionCommitFence.__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        fence = self._mod.CompressionCommitFence()
        return "%s|%s|%s|%s" % (fence._cancelled, fence._commit_started, fence.commit_in_flight, fence._admission_revoked)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
