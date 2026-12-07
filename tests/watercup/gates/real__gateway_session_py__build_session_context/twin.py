"""twin for gateway/session.py:build_session_context."""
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
    PY_FN = "build_session_context"
    C_FN = "build_session_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform
        src_cls = vars(self._mod).get("SessionSource")
        if src_cls is None:
            return "noclass"
        source = src_cls(platform=Platform.LOCAL, chat_id="1")
        config = types.SimpleNamespace(group_sessions_per_user=True, thread_sessions_per_user=False, get_connected_platforms=lambda: [])
        try:
            r = self._fn(source, config)
            return "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
