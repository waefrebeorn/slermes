"""twin for gateway/platforms/base.py:get_pending_message."""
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
    PY_FN = "get_pending_message"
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
        R._pending_messages = {}
        if fx.get("present"):
            R._pending_messages["k"] = types.SimpleNamespace(token=fx.get("token"))
        r = R.get_pending_message("k")
        state = "gone" if "k" not in R._pending_messages else "left"
        return "%s|%s" % (getattr(r, "token", None) or "none", state if fx.get("present") else "absent")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
