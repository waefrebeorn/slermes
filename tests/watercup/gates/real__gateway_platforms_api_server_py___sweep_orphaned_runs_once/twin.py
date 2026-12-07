"""twin for gateway/platforms/api_server.py:_sweep_orphaned_runs_once."""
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
    PY_FN = "_sweep_orphaned_runs_once"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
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
        seen = {}
        def _once(adapter, now=None):
            seen["now"] = now
        saved = _runs._sweep_orphaned_runs_once
        try:
            _runs._sweep_orphaned_runs_once = _once
            R._sweep_orphaned_runs_once(fx.get("now"))
            return "SWEEP|%s" % (int(seen.get("now")) if seen.get("now") is not None else "none")
        finally:
            _runs._sweep_orphaned_runs_once = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
