"""twin for gateway/platforms/base.py:cache_image_from_url."""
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
    PY_FN = "cache_image_from_url"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        seen = {}
        async def _fake(url, ext, retries, *, media_type, accept, cache_fn, log_label):
            seen.update(url=url, ext=ext, retries=retries, media_type=media_type, accept=accept, cache_fn=getattr(cache_fn, "__name__", "?"), log_label=log_label)
            return "PATH"
        saved = mod._cache_media_from_url
        try:
            mod._cache_media_from_url = _fake
            _aio.run(self._fn(fx.get("url") or "", fx.get("ext") or ".jpg", int(fx.get("retries") or 2)))
            return "%s|%s|%d|%s|%s|%s|%s" % (seen.get("url"), seen.get("ext"), seen.get("retries"), seen.get("media_type"), seen.get("accept"), seen.get("cache_fn"), seen.get("log_label"))
        finally:
            mod._cache_media_from_url = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
