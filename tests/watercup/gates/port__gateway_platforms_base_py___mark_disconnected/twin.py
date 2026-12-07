"""twin for gateway/platforms/base.py:BasePlatformAdapter._mark_disconnected."""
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
    PY_FN = "BasePlatformAdapter._mark_disconnected"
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
        R._fatal_error_code = "E" if fx.get("has_fatal") else None
        R._fatal_error_message = "boom" if fx.get("has_fatal") else None
        calls = []
        def _write(ctx, **kw):
            calls.append(ctx)
        R._write_runtime_status_safe = _write
        R._mark_disconnected()
        return ("skipped|0" if fx.get("has_fatal") else "disconnected|0") if not calls or calls[0] == "disconnected" else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
