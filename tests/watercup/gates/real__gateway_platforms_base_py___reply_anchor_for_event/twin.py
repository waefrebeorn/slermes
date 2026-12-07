"""twin for gateway/platforms/base.py:_reply_anchor_for_event."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_reply_anchor_for_event"
    C_FN = "gw_reply_anchor_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        src = types.SimpleNamespace(platform=fx.get("platform"), thread_id=fx.get("thread_id"), chat_type=fx.get("chat_type"))
        ev = types.SimpleNamespace(reply_anchor_override=fx.get("override"), source=src, raw_message={"_hermes_no_thread_response": 1} if fx.get("slack_no_thread") else {}, internal=bool(fx.get("internal")), message_id=fx.get("message_id"), reply_to_message_id=fx.get("reply_to_id"))
        r = self._fn(ev)
        return str(r) if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
