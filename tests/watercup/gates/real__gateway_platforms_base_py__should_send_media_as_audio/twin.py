"""twin for gateway/platforms/base.py:should_send_media_as_audio."""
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
    PY_FN = "should_send_media_as_audio"
    C_FN = "gw_should_audio_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        if fx.get("is_enum"):
            from gateway.config import Platform as _Platform
            plat = _Platform[(fx.get("platform") or "LOCAL").upper()]
        else:
            plat = fx.get("platform")
        return "1" if self._fn(plat, fx.get("ext") or "", is_voice=bool(fx.get("is_voice"))) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
