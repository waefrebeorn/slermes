"""twin for gateway/platforms/base.py:send_image_file."""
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
    PY_FN = "send_image_file"
    C_FN = "gw_restart_pending_core"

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
        seen = {}
        async def _fb(m, k, p, chat_id, caption, reply_to, metadata=None, **kw):
            seen.update(method=m, kind=k, path=p, chat_id=chat_id, caption=caption, reply_to=reply_to)
            return "FB"
        R._send_media_fallback_notice = _fb
        call_args = {"chat_id": fx.get("chat_id") or ""}
        if "send_image_file" == "send_document":
            call_args.update(file_path=fx.get("file_path") or "", caption=fx.get("caption"), file_name=fx.get("file_name"), reply_to=fx.get("reply_to"))
        elif "send_image_file" == "send_image_file":
            call_args.update(image_path=fx.get("image_path") or "", caption=fx.get("caption"), reply_to=fx.get("reply_to"))
        else:
            call_args.update(video_path=fx.get("video_path") or "", caption=fx.get("caption"), reply_to=fx.get("reply_to"))
        _aio.run(getattr(R, "send_image_file")(**call_args))
        return "%s|%s|%s|%s|%s|%s" % (seen.get("method"), seen.get("kind"), seen.get("path") or "", seen.get("chat_id") or "", seen.get("caption") or "", seen.get("reply_to") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
