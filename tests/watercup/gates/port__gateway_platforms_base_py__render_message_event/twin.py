"""twin for gateway/platforms/base.py:render_message_event."""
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
    PY_FN = "render_message_event"
    C_FN = "gw_render_event_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.BasePlatformAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        R = object.__new__(_Sub)
        from gateway.stream_events import MessageChunk, MessageStop, Commentary
        kind = fx.get("kind")
        if kind == "chunk":
            ev = MessageChunk(text=fx.get("text") or "")
        elif kind == "stop":
            ev = MessageStop(final=bool(fx.get("final_flag")))
        elif kind == "commentary":
            ev = Commentary(text=fx.get("text") or "")
        else:
            ev = object()
        calls = []
        sink = types.SimpleNamespace(on_delta=lambda t: calls.append("delta:" + t), on_segment_break=lambda: calls.append("segment-break"), on_commentary=lambda t: calls.append("commentary:" + t))
        R.render_message_event(ev, sink)
        return calls[0] if calls else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
