"""twin for gateway/platforms/base.py:_unwrap_ephemeral."""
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
    PY_FN = "_unwrap_ephemeral"
    C_FN = "*gw_unwrap_ephemeral_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _SubPlain(mod.BasePlatformAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        class _Sub(mod.BasePlatformAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
            async def delete_message(self, *a, **kw):
                return True
        R = object.__new__(_Sub if fx.get("delete_overridden") else _SubPlain)
        R._get_ephemeral_system_ttl_default = lambda: fx.get("ttl") or 0
        if fx.get("is_eph"):
            resp = mod.EphemeralReply(text=fx.get("text") or "", ttl_seconds=fx.get("ttl"))
        else:
            resp = fx.get("text")
        r = R._unwrap_ephemeral(resp)
        return ("eph|%d" % r[1]) if fx.get("is_eph") else ("plain|%d" % r[1])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
