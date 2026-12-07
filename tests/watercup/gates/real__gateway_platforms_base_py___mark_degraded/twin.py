"""twin for gateway/platforms/base.py:_mark_degraded."""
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
    PY_FN = "_mark_degraded"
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
        seen = []
        R._write_runtime_status_safe = lambda state, platform_state=None, error_code=None, error_message=None: seen.append((state, platform_state, error_code, error_message))
        R._mark_degraded()
        s = seen[0]
        return "%s|%s|%s|%s" % (s[0], s[1], s[2] if s[2] else "none", s[3])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
