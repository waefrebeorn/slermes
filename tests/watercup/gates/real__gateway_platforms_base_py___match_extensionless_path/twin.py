"""twin for gateway/platforms/base.py:_match_extensionless_path."""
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
    PY_FN = "_match_extensionless_path"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import re as _re
        saved = mod.validate_media_delivery_path
        valid = set(fx.get("valid") or [])
        def _validate(p, *a, **kw):
            return str(p) if str(p) in valid else None
        try:
            mod.validate_media_delivery_path = _validate
            pat = getattr(mod, "_MEDIA_TAG_RE", None) or getattr(mod, "MEDIA_TAG_RE", None) or getattr(mod, "MEDIA_EXTENSIONLESS_TAG_RE", None)
            m = pat.search(fx.get("scan") or "") if pat else None
            if m is None:
                return "none"
            r = self._fn(fx.get("scan") or "", m)
            return "none" if r is None else "%s|%d" % (r[0], r[1])
        finally:
            mod.validate_media_delivery_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
