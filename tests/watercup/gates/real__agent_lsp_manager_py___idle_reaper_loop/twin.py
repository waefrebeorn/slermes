"""twin for agent/lsp/manager.py:_idle_reaper_loop."""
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
    PY_MODULE = "agent/lsp/manager.py"
    PY_FN = "_idle_reaper_loop"
    C_FN = "_idle_reaper_loop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPService")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls(enabled=False, wait_mode="document", wait_timeout=1.0, install_strategy="off", idle_timeout=0)
        async def _main():
            t = asyncio.create_task(obj._idle_reaper_loop())
            await asyncio.sleep(0)
            t.cancel()
            try:
                await t
            except asyncio.CancelledError:
                pass
            return str(t.cancelled())
        return str(asyncio.run(_main()))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
