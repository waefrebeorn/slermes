"""twin for gateway/relay/adapter.py:_seal_open_draft."""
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
    PY_FN = "_seal_open_draft"
    C_FN = "_seal_open_draft"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._open_draft_by_chat = {k: "d1" for k in (fx.get("open_keys") or [])}
        R._sealed_draft_by_chat = {}
        R._transport = None
        r = _asyncio.run(R._seal_open_draft(fx.get("chat_id") or "c1", fx.get("content") or "hi", fx.get("metadata"), draft_key=fx.get("draft_key")))
        tomb = "1" if fx.get("draft_key") in R._sealed_draft_by_chat else "0"
        return "%s|%s|tomb:%s|open:%d" % (r.success, r.error, tomb, len(R._open_draft_by_chat))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
