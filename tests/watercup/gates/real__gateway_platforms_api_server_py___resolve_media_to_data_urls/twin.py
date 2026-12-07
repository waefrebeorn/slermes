"""twin for gateway/platforms/api_server.py:_resolve_media_to_data_urls."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_resolve_media_to_data_urls"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        root = Path(r"C:/Users/eman5/AppData/Local/hermes/cache/scratch/wc_cache_root")
        root.mkdir(parents=True, exist_ok=True)
        img_path = root / "pic.png"
        img_path.write_bytes(bytes.fromhex(fx.get("file_hex") or ""))
        saved = mod.validate_media_delivery_path
        try:
            mod.validate_media_delivery_path = lambda p, session_key="": (str(img_path) if fx.get("validate_ok") else None)
            r = self._fn(fx.get("text") or "")
            return r
        finally:
            mod.validate_media_delivery_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
