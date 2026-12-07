"""twin for gateway/relay/adapter.py:abandon_open_draft."""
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
    PY_FN = "abandon_open_draft"
    C_FN = "abandon_open_draft"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._match_open_draft = lambda chat_id, metadata: fx.get("matched_key")
        async def _fake_seal(chat_id, content, metadata, draft_key=None):
            return types.SimpleNamespace(success=False, error="no transport")
        R._seal_open_draft = _fake_seal
        r = _asyncio.run(R.abandon_open_draft(fx.get("chat_id") or "c1", "text", fx.get("metadata")))
        return "%s|%s" % (r.success, r.error or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
