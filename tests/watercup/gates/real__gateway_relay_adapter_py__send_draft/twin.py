"""twin for gateway/relay/adapter.py:send_draft."""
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
    PY_FN = "send_draft"
    C_FN = "send_draft"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R.supports_draft_streaming = lambda chat_id=None: bool(fx.get("supports_draft"))
        R._transport = None
        R._sealed_draft_by_chat = {}
        R._open_draft_by_chat = {}
        try:
            r = _asyncio.run(R.send_draft(fx.get("chat_id") or "c1", 42, "hi"))
            return "%s|%s" % (r.success, r.error or "none")
        except NotImplementedError as e:
            return "raise:%s" % type(e).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
