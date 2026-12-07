"""twin for gateway/relay/adapter.py:send."""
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
    PY_FN = "send"
    C_FN = "send"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._transport = None
        async def _no_seal(chat_id, content, metadata, interim):
            return None
        R._absorb_into_open_draft = _no_seal
        r = _asyncio.run(R.send(fx.get("chat_id") or "c1", fx.get("content") or "hi"))
        return "%s|%s" % (r.success, r.error or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
