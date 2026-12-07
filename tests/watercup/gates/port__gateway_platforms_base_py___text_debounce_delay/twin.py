"""twin for gateway/platforms/base.py:_text_debounce_delay."""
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
    PY_FN = "_text_debounce_delay"
    C_FN = "gw_text_debounce_delay_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import time as _time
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
        R._busy_text_debounce_seconds = float(fx.get("soft") or 0)
        R._busy_text_hard_cap_seconds = float(fx.get("hard") or 0)
        store = {}
        if fx.get("present"):
            store["k"] = types.SimpleNamespace(first_ts=float(fx.get("first_ts") or 0), last_ts=float(fx.get("last_ts") or 0))
        R._text_debounce_store = lambda: store
        saved = _time.monotonic
        try:
            _time.monotonic = lambda: float(fx.get("now") or 0)
            return "%g" % R._text_debounce_delay("k")
        finally:
            _time.monotonic = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
