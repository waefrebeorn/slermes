"""twin for gateway/platforms/base.py:_notify_media_delivery_failure."""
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
    PY_FN = "_notify_media_delivery_failure"
    C_FN = "gw_notify_failure_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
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
        from gateway.config import Platform as _Platform
        R.platform = _Platform[(fx.get("platform") or "LOCAL").upper()]
        sent = []
        async def _emit(chat_id, text, metadata=None):
            sent.append(text)
            if fx.get("emit_kind") == 2:
                raise RuntimeError("boom")
            return types.SimpleNamespace(success=(fx.get("emit_kind") == 0), error="sendfail" if fx.get("emit_kind") == 1 else None)
        R.emit_warning = _emit
        _aio.run(R._notify_media_delivery_failure(fx.get("chat_id") or "c1", fx.get("media_path") or "", is_voice=bool(fx.get("is_voice"))))
        text = sent[0] if sent else ""
        if fx.get("emit_kind") == 0:
            return "sent|" + text
        return "logged|" + text

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
