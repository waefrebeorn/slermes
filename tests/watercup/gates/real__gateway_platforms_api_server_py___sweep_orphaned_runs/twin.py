"""twin for gateway/platforms/api_server.py:_sweep_orphaned_runs."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_sweep_orphaned_runs"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        import gateway.platforms.api_server_runs as _runs
        class _Sub(mod.APIServerAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        R = object.__new__(_Sub)
        seen = []
        async def _sweep(adapter):
            seen.append(adapter)
        saved = _runs._sweep_orphaned_runs
        try:
            _runs._sweep_orphaned_runs = _sweep
            _aio.run(R._sweep_orphaned_runs())
            return "SWEEP" if seen and seen[0] is R else "none"
        finally:
            _runs._sweep_orphaned_runs = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
