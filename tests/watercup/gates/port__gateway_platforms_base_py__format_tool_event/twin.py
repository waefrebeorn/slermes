"""twin for gateway/platforms/base.py:format_tool_event."""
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
    PY_FN = "format_tool_event"
    C_FN = "gw_tool_event_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.stream_events as _se
        import agent.display as _disp
        saved = (_disp.get_tool_emoji, _disp.prepare_tool_preview, _disp.verbose_tool_args_text)
        R = object.__new__(mod.BasePlatformAdapter) if False else None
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
        try:
            _disp.get_tool_emoji = lambda name, default=None: fx.get("emoji") or default
            _disp.prepare_tool_preview = lambda *a, **kw: types.SimpleNamespace(text=fx.get("formatted") or "")
            _disp.verbose_tool_args_text = lambda *a, **kw: fx.get("args_str") or ""
            if not fx.get("is_chunk"):
                event = object()
            else:
                event = _se.ToolCallChunk(tool_name=fx.get("tool") or "run", args=fx.get("args"), preview=fx.get("preview"))
            r = R.format_tool_event(event, mode="verbose" if fx.get("verbose") else "all")
            if r is None:
                return "none"
            return r
        finally:
            (_disp.get_tool_emoji, _disp.prepare_tool_preview, _disp.verbose_tool_args_text) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
