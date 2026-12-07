"""twin for gateway/platforms/base.py:validate_inbound_media_size."""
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
    PY_FN = "validate_inbound_media_size"
    C_FN = "gw_validate_inbound_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.get_inbound_media_max_bytes
        try:
            mod.get_inbound_media_max_bytes = lambda: fx.get("limit") or 0
            kw = {}
            if fx.get("has_max"):
                kw["max_bytes"] = fx.get("max_bytes")
            self._fn(int(fx.get("size") or 0), media_type=fx.get("media_type") or "media", **kw)
            return "ok"
        except ValueError as exc:
            return "raise:" + str(exc)
        finally:
            mod.get_inbound_media_max_bytes = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
