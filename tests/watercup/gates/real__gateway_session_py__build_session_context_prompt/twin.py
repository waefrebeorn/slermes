"""twin for gateway/session.py:build_session_context_prompt."""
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
    PY_FN = "build_session_context_prompt"
    C_FN = "build_session_context_prompt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform
        src_cls = vars(self._mod).get("SessionSource")
        if src_cls is None:
            return "noclass"
        source = src_cls(platform=Platform.LOCAL, chat_id="1")
        ctx = types.SimpleNamespace(source=source)
        try:
            r = self._fn(ctx)
            return "value:%s" % str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
