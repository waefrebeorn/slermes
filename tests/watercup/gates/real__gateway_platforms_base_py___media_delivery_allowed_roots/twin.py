"""twin for gateway/platforms/base.py:_media_delivery_allowed_roots."""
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
    PY_FN = "_media_delivery_allowed_roots"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.media_policy as _mp
        from pathlib import Path as _P
        saved = (mod.MEDIA_DELIVERY_SAFE_ROOTS, mod._profile_cache_roots, mod._kanban_attachment_roots, _mp.media_delivery_allow_dirs)
        saved_env = os.environ.get("USERPROFILE")
        try:
            mod.MEDIA_DELIVERY_SAFE_ROOTS = [_P(p) for p in (fx.get("safe_roots") or [])]
            mod._profile_cache_roots = lambda: [_P(p) for p in (fx.get("profile_roots") or [])]
            mod._kanban_attachment_roots = lambda: [_P(p) for p in (fx.get("kanban_roots") or [])]
            _mp.media_delivery_allow_dirs = lambda: fx.get("allow_dirs") or ""
            mod.media_delivery_allow_dirs = _mp.media_delivery_allow_dirs
            os.environ["USERPROFILE"] = fx.get("home") or ""
            r = self._fn()
            return ",".join(str(p).replace("\\", "/") for p in r)
        finally:
            (mod.MEDIA_DELIVERY_SAFE_ROOTS, mod._profile_cache_roots, mod._kanban_attachment_roots, _mp.media_delivery_allow_dirs) = saved
            mod.media_delivery_allow_dirs = saved[3]
            if saved_env is None:
                os.environ.pop("USERPROFILE", None)
            else:
                os.environ["USERPROFILE"] = saved_env


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
