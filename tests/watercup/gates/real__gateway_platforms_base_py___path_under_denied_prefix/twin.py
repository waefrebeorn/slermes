"""twin for gateway/platforms/base.py:_path_under_denied_prefix."""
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
    PY_FN = "_path_under_denied_prefix"
    C_FN = "gw_path_under_denied_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from pathlib import Path as _P
        saved_denied = mod._media_delivery_denied_paths
        saved_resolve = mod._resolve_path
        saved_home = os.environ.get("USERPROFILE")
        saved_home2 = os.environ.get("HOME")
        try:
            mod._media_delivery_denied_paths = lambda: [_P(d) for d in (fx.get("denied") or [])]
            mod._resolve_path = lambda p, strict=False, expand=False: p
            os.environ["USERPROFILE"] = fx.get("home") or ""
            os.environ["HOME"] = fx.get("home") or ""
            r = self._fn(_P(fx.get("path") or ""))
            return "1" if r else "0"
        finally:
            mod._media_delivery_denied_paths = saved_denied
            mod._resolve_path = saved_resolve
            if saved_home is None:
                os.environ.pop("USERPROFILE", None)
            else:
                os.environ["USERPROFILE"] = saved_home
            if saved_home2 is None:
                os.environ.pop("HOME", None)
            else:
                os.environ["HOME"] = saved_home2


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
