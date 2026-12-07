"""twin for gateway/platforms/base.py:get_screenshot_cache_dir."""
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
    PY_FN = "get_screenshot_cache_dir"
    C_FN = "gw_get_dir_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_constants as _hc
        saved_const = mod.SCREENSHOT_CACHE_DIR
        saved_dir = _hc.get_hermes_dir
        saved_secure = mod._secure_media_cache_dir
        try:
            mod.SCREENSHOT_CACHE_DIR = Path(fx.get("const_path") or "") if fx.get("patched") else saved_const
            _hc.get_hermes_dir = lambda new, old: Path(fx.get("hermes_path") or "")
            mod.get_hermes_dir = _hc.get_hermes_dir
            mod._secure_media_cache_dir = lambda d: None
            return str(self._fn()).replace("\\", "/")
        finally:
            mod.SCREENSHOT_CACHE_DIR = saved_const
            _hc.get_hermes_dir = saved_dir
            mod.get_hermes_dir = saved_dir
            mod._secure_media_cache_dir = saved_secure

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
