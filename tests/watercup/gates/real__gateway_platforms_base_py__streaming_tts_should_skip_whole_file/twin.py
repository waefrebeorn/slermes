"""twin for gateway/platforms/base.py:streaming_tts_should_skip_whole_file."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base_streaming_tts.py"
    PY_FN = "streaming_tts_should_skip_whole_file"
    C_FN = "gw_turn_key_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        ev = types.SimpleNamespace(message_id=fx.get("event_message_id"), platform_update_id=fx.get("event_update_id")) if fx.get("event_message_id") is not None or fx.get("event_update_id") is not None else None
        marker = fx.get("marker") if fx.get("marker_present") else None
        r = self._fn(set(fx.get("completed") or []), fx.get("session_key"), marker, event=ev)
        return "1" if r else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
