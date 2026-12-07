"""twin for gateway/platforms/base.py:_get_human_delay."""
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
    PY_FN = "_get_human_delay"
    C_FN = "gw_human_delay_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import random as _rand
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
        R._human_delay_range_ms = (fx.get("lo"), fx.get("hi")) if fx.get("has_bounds") else None
        saved = _rand.uniform
        try:
            _rand.uniform = lambda a, b: fx.get("uniform") or 0.0
            return "%g" % R._get_human_delay()
        finally:
            _rand.uniform = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
