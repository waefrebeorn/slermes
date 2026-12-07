"""twin for gateway/platforms/api_server.py:_normalize_room_dispatch."""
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
    PY_FN = "_normalize_room_dispatch"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        import gateway.platforms.api_server_room_dispatch as _rd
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
        seen = {}
        async def _norm(adapter, request, body, _api_server=None):
            seen["called"] = True
            return ({"tag": fx.get("result_tag")}, None)
        saved = _rd._normalize_room_dispatch
        try:
            _rd._normalize_room_dispatch = _norm
            r = _aio.run(R._normalize_room_dispatch(types.SimpleNamespace(), {}))
            return "delegate|%s" % (r[0].get("tag") if seen.get("called") else "none")
        finally:
            _rd._normalize_room_dispatch = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
