"""twin for gateway/run.py:_thread_metadata_for_target."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_thread_metadata_for_target"
    C_FN = "*gw_thread_metadata_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from gateway.config import Platform as _Platform
        R = object.__new__(mod.GatewayRunner)
        R._is_telegram_dm_topic_target = lambda *a, **kw: bool(fx.get("dm_topic"))
        plat = _Platform[(fx.get("platform") or "LOCAL").upper()]
        r = R._thread_metadata_for_target(plat, fx.get("chat_id"), fx.get("thread_id"), chat_type=fx.get("chat_type"), reply_to_message_id=fx.get("reply_to"))
        return "none" if r is None else json.dumps(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
