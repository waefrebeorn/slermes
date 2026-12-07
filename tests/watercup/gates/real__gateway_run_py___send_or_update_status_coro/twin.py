"""twin for gateway/run.py:_send_or_update_status_coro."""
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
    PY_FN = "_send_or_update_status_coro"
    C_FN = "gw_approval_outcome_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        calls = []
        class _Adapter:
            async def send_or_update_status(self, chat_id, status_key, content, metadata=None):
                calls.append(("sender", chat_id, status_key, content))
            async def send(self, chat_id, content, metadata=None):
                calls.append(("send", chat_id, content))
        adapter = _Adapter()
        if not fx.get("has_sender"):
            adapter.send_or_update_status = None
        _aio.run(self._fn(adapter, fx.get("chat_id") or "", fx.get("status_key") or "", fx.get("content") or "", fx.get("metadata")))
        c = calls[0]
        if c[0] == "sender":
            return "sender:%s|%s|%s" % (c[1], c[2], c[3])
        return "send:%s|%s" % (c[1], c[2])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
