"""twin for gateway/platforms/base.py:cache_media_bytes_async."""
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
    PY_FN = "cache_media_bytes_async"
    C_FN = "gw_cache_media_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import uuid as _uuid
        import asyncio as _aio
        root = Path(r"C:/Users/eman5/AppData/Local/hermes/cache/scratch/wc_cache_root")
        saved = (mod.get_inbound_media_max_bytes, _uuid.uuid4)
        patched = {}
        def _patch_dir(fn_name, sub):
            target = root / sub
            target.mkdir(parents=True, exist_ok=True)
            patched[fn_name] = getattr(mod, fn_name)
            setattr(mod, fn_name, (lambda t: (lambda: t))(target))
        try:
            mod.get_inbound_media_max_bytes = lambda: 10 ** 9
            _uuid.uuid4 = lambda: _uuid.UUID(int=0x0123456789ab0123456789ab01234567)
            _patch_dir("get_image_cache_dir", "images")
            _patch_dir("get_video_cache_dir", "video")
            _patch_dir("get_audio_cache_dir", "audio")
            _patch_dir("get_document_cache_dir", "documents")
            r = _aio.run(self._fn(bytes.fromhex(fx.get("data_hex") or ""), filename=fx.get("filename") or "", mime_type=fx.get("mime") or "", default_kind=fx.get("default_kind")))
            if r is None:
                return "none"
            return "%s|%s|%s|%s" % (r.kind, r.media_type, r.display_name, str(r.path).replace("\\", "/").replace(str(root).replace("\\", "/"), "ROOT"))
        finally:
            mod.get_inbound_media_max_bytes, _uuid.uuid4 = saved
            for fn_name, orig in patched.items():
                setattr(mod, fn_name, orig)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
