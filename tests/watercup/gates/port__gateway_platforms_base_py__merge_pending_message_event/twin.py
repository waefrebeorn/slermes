"""twin for gateway/platforms/base.py:merge_pending_message_event."""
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
    PY_FN = "merge_pending_message_event"
    C_FN = "gw_merge_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        def _ev(d):
            if d is None:
                return None
            ev = mod.MessageEvent(source=None, text=d.get("text"), message_type=getattr(mod.MessageType, (d.get("type") or "TEXT").upper()))
            ev.media_urls = list(d.get("media") or [])
            return ev
        pending = {}
        ex = _ev(fx.get("existing"))
        if ex is not None:
            pending["k"] = ex
        incoming = _ev(fx.get("event"))
        self._fn(pending, "k", incoming, merge_text=bool(fx.get("merge_text")))
        out = pending.get("k")
        return "%s|%s|%s" % (out.text or "", out.message_type.value, ",".join(out.media_urls or []))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
