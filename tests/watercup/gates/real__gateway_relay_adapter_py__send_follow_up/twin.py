"""twin for gateway/relay/adapter.py:send_follow_up."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "send_follow_up"
    C_FN = "send_follow_up"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        seen = {}
        async def _fake_fu(frame, platform=None):
            seen.update(platform=platform)
            return {"success": True, "message_id": "m7"}
        if fx.get("has_transport"):
            R._transport = types.SimpleNamespace(_identities=[("discord", "")], send_follow_up=_fake_fu)
        else:
            R._transport = None
        saved_prof = mod._profile_from_session_key
        try:
            mod._profile_from_session_key = lambda sk: fx.get("profile")
            r = _asyncio.run(R.send_follow_up(fx.get("session_key") or "s1", fx.get("kind") or "discord.interaction_token", "hi"))
            return "%s|%s|%s" % (r.success, r.error or r.message_id or "", seen.get("platform") or "none")
        finally:
            mod._profile_from_session_key = saved_prof

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
