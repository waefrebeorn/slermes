"""twin for gateway/relay/adapter.py:on_processing_complete."""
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
    PY_FN = "on_processing_complete"
    C_FN = "on_processing_complete"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        saved_ids = mod._event_ids
        calls = []
        R._ack_emoji = lambda event, chat_id: ("E", "O", "F")
        async def _fake_react(chat_id, message_id, emoji, remove=False):
            calls.append("%s:%s:%s" % ("remove" if remove else "add", chat_id, message_id))
            return True
        R._react = _fake_react
        try:
            mod._event_ids = lambda event: (fx.get("message_id"), fx.get("chat_id"))
            _outcome = mod.ProcessingOutcome.SUCCESS if fx.get("outcome") == "success" else mod.ProcessingOutcome.FAILURE
            _asyncio.run(R.on_processing_complete(types.SimpleNamespace(tag="ev"), _outcome))
            return "|".join(calls) if calls else "none"
        finally:
            mod._event_ids = saved_ids

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
