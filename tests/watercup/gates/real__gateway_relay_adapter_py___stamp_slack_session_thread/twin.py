"""twin for gateway/relay/adapter.py:_stamp_slack_session_thread."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_stamp_slack_session_thread"
    C_FN = "_stamp_slack_session_thread"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._effective_reply_in_thread = lambda: bool(fx.get("reply_in_thread"))
        R._dm_top_level_threads_as_sessions = lambda: bool(fx.get("dm_threads"))
        saved_ids = mod._event_ids
        src = types.SimpleNamespace(platform=fx.get("platform"), thread_id=fx.get("thread_id"))
        event = types.SimpleNamespace(source=src)
        try:
            mod._event_ids = lambda ev: (fx.get("message_id"), fx.get("chat_id"))
            R._stamp_slack_session_thread(event)
            return str(src.thread_id) if src.thread_id else "none"
        finally:
            mod._event_ids = saved_ids

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
