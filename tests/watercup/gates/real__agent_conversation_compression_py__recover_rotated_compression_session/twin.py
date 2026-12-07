"""twin for agent/conversation_compression.py:recover_rotated_compression_session."""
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
    PY_FN = "recover_rotated_compression_session"
    C_FN = "recover_rotated_compression_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_session_db=None, session_id="s1")
        r = self._fn(agent)
        return "None" if r is None else "recovered"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
