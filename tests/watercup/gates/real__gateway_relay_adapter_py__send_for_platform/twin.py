"""twin for gateway/relay/adapter.py:send_for_platform."""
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
    PY_FN = "send_for_platform"
    C_FN = "send_for_platform"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._scope_by_chat = {}
        R._dm_user_by_chat = {}
        R._profile_by_chat = {}
        R.fronts_platform = lambda p: bool(fx.get("fronts"))
        async def _no_seal(chat_id, content, metadata, interim):
            return None
        R._absorb_into_open_draft = _no_seal
        R._stamp_slack_unfurl = lambda platform, metadata: None
        R._with_format_hints_for_platform = lambda platform, metadata: metadata
        async def _fake_out(frame, platform=None):
            return {"success": True, "message_id": "m9"}
        R._transport = types.SimpleNamespace(send_outbound=_fake_out)
        r = _asyncio.run(R.send_for_platform(fx.get("platform") or "slack", fx.get("chat_id") or "c1", fx.get("content") or "hi"))
        return "%s|%s" % (r.success, r.error or r.message_id or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
