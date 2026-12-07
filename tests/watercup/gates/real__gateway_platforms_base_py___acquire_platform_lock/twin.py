"""twin for gateway/platforms/base.py:_acquire_platform_lock."""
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
    PY_FN = "_acquire_platform_lock"
    C_FN = "*gw_acquire_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.status as _gs
        import gateway.status_lock_dir as _sld
        R = object.__new__(mod.BasePlatformAdapter) if False else None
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
        from gateway.config import Platform as _Platform
        R.platform = _Platform.DISCORD
        R._platform_lock_takeover_allowed = bool(fx.get("takeover_allowed"))
        R._platform_lock_takeover_attempted = bool(fx.get("takeover_attempted"))
        fatal = []
        R._set_fatal_error = lambda code, msg, retryable=True: fatal.append(code)
        calls = {"n": 0}
        def _acquire(scope, identity, metadata=None):
            calls["n"] += 1
            if calls["n"] == 1:
                if fx.get("unusable"):
                    raise _sld.ScopedLockDirUnusable("/lockdir")
                return (bool(fx.get("acquired")), fx.get("existing"))
            return (bool(fx.get("second_acquired")), fx.get("existing"))
        import gateway.status_scoped_locks as _gsl2
        saved = (_gs.acquire_scoped_lock, _gs.take_over_scoped_lock_holder, _gsl2.scoped_lock_conflict)
        try:
            _gs.acquire_scoped_lock = _acquire
            _gs.take_over_scoped_lock_holder = lambda existing: 4242 if fx.get("takeover_pid") else None
            _gsl2.scoped_lock_conflict = lambda existing, desc: ("conflict-msg", bool(fx.get("own_home")))
            r = R._acquire_platform_lock(fx.get("scope") or "discord", "ident1", "Discord")
            if fx.get("unusable"):
                return "fatal:lock_dir_unusable"
            if r:
                return "acquired-takeover" if calls["n"] > 1 else "acquired"
            return "fatal:" + (fatal[0] if fatal else "?")
        finally:
            (_gs.acquire_scoped_lock, _gs.take_over_scoped_lock_holder, _gsl2.scoped_lock_conflict) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
