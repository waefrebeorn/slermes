"""twin for gateway/platforms/base.py:_reply_anchor_for_event."""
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
    PY_FN = "_reply_anchor_for_event"
    C_FN = "gw_reply_anchor_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from gateway.config import Platform as _Platform
        saved_trait = mod._registered_trait
        plat = _Platform[(fx.get("platform") or "LOCAL").upper()]
        source = types.SimpleNamespace(platform=plat, thread_id=fx.get("thread_id"), chat_type=fx.get("chat_type"))
        event = types.SimpleNamespace(source=source, message_id=fx.get("message_id"), reply_to_message_id=fx.get("reply_to"), reply_anchor_override=fx.get("override_v") if fx.get("has_override") else None, internal=bool(fx.get("internal")), raw_message=fx.get("raw_message"))
        try:
            mod._registered_trait = lambda p, trait, default=False: bool(fx.get("trait"))
            r = self._fn(event)
            return "none" if r is None else str(r)
        finally:
            mod._registered_trait = saved_trait

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
