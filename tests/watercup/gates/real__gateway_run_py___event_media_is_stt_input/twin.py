"""twin for gateway/run.py:_event_media_is_stt_input."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_event_media_is_stt_input"
    C_FN = "gw_event_media_is_stt_input"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.platforms.base import MessageType as _MT
        mtmap = {"PHOTO": _MT.PHOTO, "AUDIO": _MT.AUDIO, "VIDEO": _MT.VIDEO, "VOICE": _MT.VOICE, "DOCUMENT": _MT.DOCUMENT, "TEXT": _MT.TEXT}
        ev = types.SimpleNamespace(
            media_types=fx.get("media_types") or [],
            message_type=mtmap.get(fx.get("message_type")) if fx.get("message_type") else None,
            media_urls=fx.get("media_urls") or [])
        return "1" if self._fn(ev, fx.get("index") or 0) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
