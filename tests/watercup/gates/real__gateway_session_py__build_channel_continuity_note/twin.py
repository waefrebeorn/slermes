"""twin for gateway/session.py:build_channel_continuity_note."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/session.py"
    PY_FN = "build_channel_continuity_note"
    C_FN = "build_channel_continuity_note"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform
        entry = types.SimpleNamespace(prev_session_id="p1", reset_had_activity=True)
        source = types.SimpleNamespace(platform=Platform.LOCAL)
        return "None" if self._fn(entry, source) is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
