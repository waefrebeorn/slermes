"""twin for gateway/platforms/api_server.py:get_chat_info."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "get_chat_info"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        class _Sub(mod.APIServerAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        R = object.__new__(_Sub)
        R.get_chat_info = mod.APIServerAdapter.get_chat_info.__get__(R)
        R._host = fx.get("host") or ""
        R._port = fx.get("port")
        r = _aio.run(R.get_chat_info("c1"))
        return "%s|%s|%s|%s" % (r.get("name"), r.get("type"), r.get("host"), r.get("port"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
