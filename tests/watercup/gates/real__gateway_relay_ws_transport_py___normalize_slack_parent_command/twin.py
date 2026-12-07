"""twin for gateway/relay/ws_transport.py:_normalize_slack_parent_command."""
import asyncio
import contextlib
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
    PY_MODULE = "gateway/relay/ws_transport.py"
    PY_FN = "_normalize_slack_parent_command"
    C_FN = "_normalize_slack_parent_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import gateway.platforms.base as _bp
            mt = _bp.MessageType.TEXT
        except Exception:
            mt = "text"
        r = self._fn(fx.get("text") or "hello", mt)
        return str(r[0]) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
