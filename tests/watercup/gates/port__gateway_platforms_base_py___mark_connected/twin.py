"""twin for gateway/platforms/base.py:BasePlatformAdapter._mark_connected."""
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
    PY_FN = "BasePlatformAdapter._mark_connected"
    C_FN = "gw_mark_connected_core"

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
        if fx.get("degraded"):
            class _SubD(_Sub):
                @property
                def send_path_degraded(self):
                    return True
            R = object.__new__(_SubD)
        R._bound_listener_base = fx.get("bound")
        calls = []
        R._mark_degraded = lambda: calls.append("degraded")
        def _write(ctx, **kw):
            calls.append(ctx + "|" + str(kw.get("listener_base") or ""))
        R._write_runtime_status_safe = _write
        R._mark_connected(listener_base=fx.get("listener"))
        if R.send_path_degraded:
            return "degraded"
        return calls[0] if calls else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
