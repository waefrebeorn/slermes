"""twin for agent/auxiliary_client.py:_aggregate_chat_stream_async."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_aggregate_chat_stream_async"
    C_FN = "_aggregate_chat_stream_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_timing = getattr(mod, "_notify_aux_timing_response", None)
        saved_prog = getattr(mod, "_notify_aux_progress", None)
        try:
            if saved_timing is not None:
                mod._notify_aux_timing_response = lambda *a, **kw: None
            if saved_prog is not None:
                mod._notify_aux_progress = lambda *a, **kw: None
            async def _agen():
                yield types.SimpleNamespace(id="c1", model="m", choices=[types.SimpleNamespace(finish_reason="stop", delta=types.SimpleNamespace(content="Hi"))])
            import asyncio as _aio
            r = _aio.run(mod._aggregate_chat_stream_async(_agen(), model="m"))
            try:
                return str(r.choices[0].message.content)
            except Exception:
                return type(r).__name__
        finally:
            if saved_timing is not None:
                mod._notify_aux_timing_response = saved_timing
            if saved_prog is not None:
                mod._notify_aux_progress = saved_prog

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
