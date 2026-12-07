"""twin for gateway/relay/adapter.py:_apply_slack_thread_anchor."""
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
    PY_FN = "_apply_slack_thread_anchor"
    C_FN = "_apply_slack_thread_anchor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._platform_by_chat = dict(fx.get("platform_by_chat") or {})
        R._resolve_reply_to_for_send = lambda chat_id, reply_to, metadata: fx.get("effective")
        md = dict(fx.get("metadata") or {})
        r = R._apply_slack_thread_anchor(fx.get("chat_id") or "c1", fx.get("reply_to"), md)
        return "%s|mirror:%s|thread:%s" % (r if r else "none", md.get("reply_to_message_id") or "none", md.get("thread_id") or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
