"""twin for agent/lsp/manager.py:_start_idle_reaper."""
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
    PY_FN = "_start_idle_reaper"
    C_FN = "_start_idle_reaper"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPService")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls(enabled=False, wait_mode="document", wait_timeout=1.0, install_strategy="off", idle_timeout=0)
        async def _main():
            await obj._start_idle_reaper()
            return type(obj._idle_reaper_task).__name__
        return str(asyncio.run(_main()))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
