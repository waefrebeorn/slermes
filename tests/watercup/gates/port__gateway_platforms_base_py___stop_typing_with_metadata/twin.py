"""twin for gateway/platforms/base.py:_stop_typing_with_metadata."""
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
    PY_FN = "_stop_typing_with_metadata"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        class _Sub(mod.BasePlatformAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        R = object.__new__(_Sub)
        seen = []
        async def _stop(chat_id, metadata=None):
            seen.append((chat_id, metadata))
        R.stop_typing = _stop
        meta = fx.get("metadata")
        _aio.run(R._stop_typing_with_metadata(fx.get("chat_id") or "c1", meta))
        return "called-metadata" if seen and seen[0][1] is not None else "called-plain"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
