"""twin for agent/auxiliary_client.py:_aggregate_chat_stream."""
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
    PY_FN = "_aggregate_chat_stream"
    C_FN = "_aggregate_chat_stream"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.auxiliary_stream_watchdog")
        calls = []
        def _consume(chunks, acc, no_progress=None):
            calls.append("consume")
            for ch in chunks:
                acc.feed(ch)
        stub.consume_chat_stream = _consume
        stub._close_chunk_stream = lambda chunks, allow_aclose=False: calls.append("close")
        saved_wd = sys.modules.get("agent.auxiliary_stream_watchdog")
        mod = self._mod
        saved_timing = getattr(mod, "_notify_aux_timing_response", None)
        saved_prog = getattr(mod, "_notify_aux_progress", None)
        try:
            sys.modules["agent.auxiliary_stream_watchdog"] = stub
            if saved_timing is not None:
                mod._notify_aux_timing_response = lambda *a, **kw: None
            if saved_prog is not None:
                mod._notify_aux_progress = lambda *a, **kw: None
            chunk = types.SimpleNamespace(id="c1", model="m", choices=[types.SimpleNamespace(finish_reason="stop", delta=types.SimpleNamespace(content="Hi"))])
            r = self._fn([chunk], model="m")
            text = ""
            try:
                text = r.choices[0].message.content or ""
            except Exception:
                text = type(r).__name__
            return "done:%s:%s" % (text, ",".join(calls))
        finally:
            if saved_wd is None:
                sys.modules.pop("agent.auxiliary_stream_watchdog", None)
            else:
                sys.modules["agent.auxiliary_stream_watchdog"] = saved_wd
            if saved_timing is not None:
                mod._notify_aux_timing_response = saved_timing
            if saved_prog is not None:
                mod._notify_aux_progress = saved_prog

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
