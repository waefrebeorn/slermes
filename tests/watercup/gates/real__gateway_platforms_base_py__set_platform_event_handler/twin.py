"""twin for gateway/platforms/base.py:set_platform_event_handler."""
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
    PY_FN = "set_platform_event_handler"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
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
        class _H:
            token = None
        h = _H() if fx.get("token") else None
        if h is not None:
            h.token = fx.get("token")
        R.set_platform_event_handler(h)
        cur = getattr(R, "_platform_event_handler", None) or getattr(R, "platform_event_handler", None)
        return "handler|" + str(getattr(cur, "token", None) or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
