"""twin for agent/conversation_compression.py:compress_context."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "compress_context"
    C_FN = "compress_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        comp = types.SimpleNamespace(should_compress_info=lambda tokens=None: (False, None), should_compress=lambda: False, compress=lambda messages, **kw: (list(messages), "sp"))
        agent = types.SimpleNamespace(context_compressor=comp, compression_enabled=True, session_id="s1", model="m1", provider="p1", base_url="", api_key="", api_mode="chat", platform=None, _gateway_session_key=None, tools=[], _emit_status=lambda *a, **kw: None, _touch_activity=lambda *a, **kw: None, status_callback=None)
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        r, _sp = self._fn(agent, msgs, "sys")
        return str(len(r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
