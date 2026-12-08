"""twin for agent/lsp/protocol.py:read_message."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/protocol.py"
    PY_FN = "read_message"
    C_FN = "read_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        enc = self._mod.encode_message({"jsonrpc": "2.0", "id": 1, "method": "initialize"})
        async def _main():
            reader = asyncio.StreamReader()
            reader.feed_data(enc)
            reader.feed_eof()
            return await self._fn(reader)
        r = asyncio.run(_main())
        return str(r.get("method")) if isinstance(r, dict) else str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
