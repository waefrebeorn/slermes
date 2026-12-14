"""twin for gateway/platforms/base.py:cache_image_from_bytes_async."""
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
    PY_FN = "cache_image_from_bytes_async"
    C_FN = "gw_cache_image_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import uuid as _uuid
        root = Path(r"C:/Users/eman5/AppData/Local/hermes/cache/scratch/wc_cache_root")
        saved = (mod.get_inbound_media_max_bytes, _uuid.uuid4)
        patched_dirs = {}
        def _patch_dir(fn_name, sub):
            target = root / sub
            target.mkdir(parents=True, exist_ok=True)
            patched_dirs[fn_name] = getattr(mod, fn_name)
            setattr(mod, fn_name, (lambda t: (lambda: t))(target))
        try:
            mod.get_inbound_media_max_bytes = lambda: 10 ** 9
            _uuid.uuid4 = lambda: _uuid.UUID(int=0x0123456789ab0123456789ab01234567)
            _patch_dir("get_image_cache_dir", "images")
            import asyncio as _aio
            # The signature default is ext=".jpg"; an EXPLICIT empty string is not the default, so
            # `or ".jpg"` was unfaithful -- it turned a deliberate "" into ".jpg" and the port (which
            # honours the empty ext) disagreed on exactly those fixtures.
            ext = fx["ext"] if "ext" in fx else ".jpg"
            r = _aio.run(self._fn(bytes.fromhex(fx.get("data_hex") or ""), ext))
            return r.replace("\\", "/").replace(str(root).replace("\\", "/"), "ROOT")
        finally:
            mod.get_inbound_media_max_bytes, _uuid.uuid4 = saved
            for fn_name, orig in patched_dirs.items():
                setattr(mod, fn_name, orig)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
