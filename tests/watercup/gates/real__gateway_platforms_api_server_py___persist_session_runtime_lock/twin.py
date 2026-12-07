"""twin for gateway/platforms/api_server.py:_persist_session_runtime_lock."""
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
    PY_FN = "_persist_session_runtime_lock"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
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
        calls = []
        if fx.get("store_present"):
            def _set_lock(sid, lock):
                calls.append((sid, lock))
            R._store_beside = lambda db: types.SimpleNamespace(sessions=types.SimpleNamespace(set_runtime_lock=_set_lock))
        else:
            R._store_beside = lambda db: None
        R._ensure_store = lambda: object()
        rr = {"persisted_lock": bool(fx.get("persisted_lock")), "require_model_lock": bool(fx.get("require_lock")), "requested": {"model": fx.get("model"), "provider": fx.get("provider")}, "model_options": {}}
        r = R._persist_session_runtime_lock(fx.get("session_id") or "s1", rr)
        return "True" if r else "False"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
