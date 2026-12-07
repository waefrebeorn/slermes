"""twin for gateway/platforms/base.py:send_multiple_images."""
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
    PY_FN = "send_multiple_images"
    C_FN = "gw_multi_images_core"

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
        R.platform = _Platform.DISCORD
        routes = []
        outs = list(fx.get("outcomes") or [])
        def _result():
            o = outs.pop(0) if outs else {"success": True}
            if o.get("raises"):
                raise RuntimeError("send fail")
            return types.SimpleNamespace(success=bool(o.get("success")), link_fallback=bool(o.get("link_fallback")), error=o.get("error"))
        async def _img(chat_id=None, image_url=None, caption=None, metadata=None, **kw):
            routes.append("image")
            return _result()
        async def _anim(chat_id=None, animation_url=None, caption=None, metadata=None, **kw):
            routes.append("anim")
            return _result()
        async def _file(chat_id=None, image_path=None, caption=None, metadata=None, **kw):
            routes.append("file")
            return _result()
        R.send_image = _img
        R.send_animation = _anim
        R.send_image_file = _file
        R._is_animation_url = lambda url: (fx.get("anim_flags") or [])[len(routes)] if len(routes) < len(fx.get("anim_flags") or []) else False
        images = [(im[0], im[1] if len(im) > 1 else "") for im in (fx.get("images") or [])]
        r = _aio.run(R.send_multiple_images(fx.get("chat_id") or "c1", images))
        return "%s|%d|%s" % (",".join(routes), 1 if r.success else 0, r.error or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
