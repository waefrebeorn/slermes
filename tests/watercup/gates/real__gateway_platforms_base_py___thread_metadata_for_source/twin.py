"""twin for gateway/platforms/base.py:_thread_metadata_for_source."""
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
    PY_FN = "_thread_metadata_for_source"
    C_FN = "gw_thread_meta_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        src = types.SimpleNamespace(platform=fx.get("platform"), thread_id=fx.get("thread_id"), chat_type=fx.get("chat_type"), scope_id=fx.get("scope_id"), message_id=fx.get("message_id"), profile=fx.get("profile"))
        r = self._fn(src, fx.get("reply_to_id"))
        if r is None:
            return "none"
        parts = []
        for k in ("thread_id", "slack_team_id", "telegram_dm_topic_reply_fallback", "direct_messages_topic_id", "telegram_reply_to_message_id", "hermes_profile"):
            if k in r:
                parts.append("%s=%s" % (k, r[k]))
        return ",".join(parts)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
