"""twin for gateway/relay/adapter.py:send_image_file."""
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
    PY_FN = "send_image_file"
    C_FN = "send_image_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        seen = {}
        async def _fake_local(chat_id, kind, path, caption, reply_to, metadata, fallback, filename=None):
            seen.update(kind=kind)
            return types.SimpleNamespace(success=True, message_id="m1")
        R._send_local_media = _fake_local
        r = _asyncio.run(R.send_image_file(fx.get("chat_id") or "c1", fx.get("path") or "/tmp/f.bin"))
        return "%s|%s|%s" % (r.success, r.message_id or "", seen.get("kind"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
