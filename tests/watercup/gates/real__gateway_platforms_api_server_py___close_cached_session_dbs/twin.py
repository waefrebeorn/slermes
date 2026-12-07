"""twin for gateway/platforms/api_server.py:_close_cached_session_dbs."""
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
    PY_FN = "_close_cached_session_dbs"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.platforms.api_server_store as _store_mod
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
        seen = []
        saved = _store_mod.close_cached_stores
        try:
            _store_mod.close_cached_stores = lambda adapter: seen.append(adapter)
            R._close_cached_session_dbs()
            return "closed" if seen and seen[0] is R else "none"
        finally:
            _store_mod.close_cached_stores = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
