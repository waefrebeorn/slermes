"""twin for gateway/relay/adapter.py:_send_lifecycle_ack."""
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
    PY_FN = "_send_lifecycle_ack"
    C_FN = "_send_lifecycle_ack"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._lifecycle_ack_tasks = set()
        calls = []
        async def _fake_send(chat_id, text, metadata=None):
            calls.append(chat_id)
        R.send = _fake_send
        async def _main():
            R._send_lifecycle_ack(fx.get("chat_id") or "c1", "ack-text", {})
            await _asyncio.sleep(0.05)
        _asyncio.run(_main())
        return "ack:%s|tasks:%d" % (calls[0] if calls else "none", len(R._lifecycle_ack_tasks))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
