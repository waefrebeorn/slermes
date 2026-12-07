"""twin for gateway/platforms/base.py:_session_key_profile."""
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
    PY_FN = "_session_key_profile"
    C_FN = "*gw_session_key_profile_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.session_identity as _si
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
        R._owner_profile = fx.get("owner_profile")
        if fx.get("store_has_resolver"):
            R._session_store = types.SimpleNamespace(_resolve_profile_for_key=lambda source: fx.get("resolver_result"))
        else:
            R._session_store = None
        saved = _si.identity_of
        source = types.SimpleNamespace(profile=fx.get("source_profile")) if fx.get("has_source") else None
        try:
            _si.identity_of = lambda s: types.SimpleNamespace(session_key_profile=fx.get("identity_profile")) if fx.get("identity_present") else None
            r = R._session_key_profile(source)
            return "none" if r is None else r
        finally:
            _si.identity_of = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
