"""twin for agent/conversation_compression.py:register_cancelled_lock_release."""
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
    PY_FN = "register_cancelled_lock_release"
    C_FN = "register_cancelled_lock_release"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        release = lambda: None
        r = fence.register_cancelled_lock_release(release)
        return "%s|%s" % (r, "set" if fence._cancelled_lock_release is release else "unset")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
