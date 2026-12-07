"""twin for gateway/platforms/base.py:_release_platform_lock."""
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
    PY_FN = "_release_platform_lock"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.status_scoped_locks as _gsl
        saved = _gsl.release_scoped_lock
        seen = []
        try:
            _gsl.release_scoped_lock = lambda scope, identity: seen.append((scope, identity))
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
            R._platform_lock_scope = fx.get("scope")
            R._platform_lock_identity = fx.get("identity")
            R._release_platform_lock()
            return "%s|%s" % (seen[0][0], seen[0][1]) if seen else "none|none"
        finally:
            _gsl.release_scoped_lock = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
