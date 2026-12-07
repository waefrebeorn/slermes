"""twin for gateway/platforms/base.py:build_source."""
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
    PY_FN = "build_source"
    C_FN = "gw_build_source_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.bot_loop_guard as _blg
        saved_bot = _blg.configured_bot_user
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
        R.platform = _Platform[(fx.get("platform") or "LOCAL").upper()]
        R.gateway_runner = None
        R._owner_profile = fx.get("owner_profile")
        R.config = None
        try:
            _blg.configured_bot_user = lambda cfg, uid: bool(fx.get("configured_bot"))
            r = R.build_source(fx.get("chat_id") or "", fx.get("chat_name"), fx.get("chat_type") or "dm", fx.get("user_id"), fx.get("user_name"), fx.get("thread_id"), fx.get("chat_topic"), fx.get("user_id_alt"), fx.get("chat_id_alt"), bool(fx.get("is_bot")), fx.get("scope_id"), fx.get("guild_id"), fx.get("parent_chat_id"), fx.get("message_id"), bool(fx.get("role_authorized")), bool(fx.get("auto_thread_created")), fx.get("auto_thread_initial_name"))
            return "|".join([str(r.platform.value), str(r.chat_id), str(r.chat_type), str(r.user_id or "none"), str(r.thread_id or "none"), str(r.chat_topic or "none"), str(r.scope_id or "none"), str(r.guild_id or "none"), str(r.parent_chat_id or "none"), str(r.message_id or "none"), "1" if r.is_bot else "0", str(r.profile or "none")])
        finally:
            _blg.configured_bot_user = saved_bot

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
