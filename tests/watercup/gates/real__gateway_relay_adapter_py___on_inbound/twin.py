"""twin for gateway/relay/adapter.py:_on_inbound."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_on_inbound"
    C_FN = "_on_inbound"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._seen_inbound = {k: None for k in (fx.get("seen") or [])}
        R._inbound_dedupe_key = lambda event: fx.get("dedupe_key")
        calls = []
        R._capture_ingress_scope = lambda event: calls.append("captured")
        async def _remember(src):
            calls.append("remembered")
        R._remember_discord_labels = _remember
        R._stamp_slack_session_thread = lambda event: None
        async def _no_consume(event):
            return False
        R._consume_prompt_response = _no_consume
        async def _no_localize(event):
            calls.append("localized")
        R._localize_inbound_media = _no_localize
        async def _fake_handle(event):
            calls.append("handled")
        R.handle_message = _fake_handle
        runner = types.SimpleNamespace(session_authority=None, allow_gateway_control=False)
        async def _handler(event):
            calls.append("handled")
        handler = _handler
        handler.__self__ = runner
        R._message_handler = handler
        saved_note = getattr(mod, "note_delivered", None)
        mod.note_delivered = lambda src: None
        event = types.SimpleNamespace(source=types.SimpleNamespace(chat_id="c1", allow_gateway_control=False), get_command=lambda: "", allow_gateway_control=False, metadata={})
        try:
            _asyncio.run(R._on_inbound(event))
            if "captured" in calls:
                return "admitted|captured|handled"
            return "dropped"
        finally:
            if saved_note is not None:
                mod.note_delivered = saved_note

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
