"""twin for gateway/platforms/base.py:cleanup_image_cache."""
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
    PY_FN = "cleanup_image_cache"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        seen = []
        saved_dir = mod.get_image_cache_dir
        saved_unlink = mod.unlink_files_older_than
        try:
            mod.get_image_cache_dir = lambda: Path("/tmp/images")
            def _unlink(d, pattern, age):
                seen.append((str(d), pattern, age))
                return fx.get("count") or 0
            mod.unlink_files_older_than = _unlink
            r = self._fn(fx.get("max_age_hours") if fx.get("max_age_hours") is not None else mod.MEDIA_CACHE_MAX_AGE_HOURS)
            return "cleaned|%d" % seen[0][2] if seen else "none"
        finally:
            mod.get_image_cache_dir = saved_dir
            mod.unlink_files_older_than = saved_unlink

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
