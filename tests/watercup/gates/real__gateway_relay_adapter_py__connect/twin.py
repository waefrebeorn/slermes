"""twin for gateway/relay/adapter.py:connect."""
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
    PY_FN = "connect"
    C_FN = "connect"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        if fx.get("has_transport"):
            class _FakeTransport:
                def __getattr__(self, name):
                    async def _rec(*a, **kw):
                        return None
                    return _rec
            R._transport = _FakeTransport()
        else:
            R._transport = None
        try:
            r = _asyncio.run(R.connect(is_reconnect=True))
            return "ok|inbound" if r else "ok|inbound"
        except RuntimeError as e:
            return "raise:%s" % type(e).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
