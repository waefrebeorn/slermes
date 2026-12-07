"""twin for gateway/relay/adapter.py:_send_media."""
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
    PY_FN = "_send_media"
    C_FN = "_send_media"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R.descriptor = types.SimpleNamespace(supports_op=lambda op: bool(fx.get("supports_op")))
        R._transport = types.SimpleNamespace() if fx.get("has_transport") else None
        r = _asyncio.run(R._send_media(fx.get("chat_id") or "c1", media_kind="image", source="x.png", source_is_path=True))
        return "none|%s" % ("send_media" if fx.get("has_transport") else "not-called") if r is None else "result"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
