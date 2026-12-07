"""twin for gateway/platforms/api_server.py:_make_run_event_callback."""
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
    PY_FN = "_make_run_event_callback"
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
        def _cb(adapter, run_id, loop, _api_server=None):
            seen["run_id"] = run_id
            return "CBOBJ"
        saved = _runs._make_run_event_callback
        try:
            _runs._make_run_event_callback = _cb
            r = R._make_run_event_callback(fx.get("run_id") or "", types.SimpleNamespace())
            return "%s|%s" % (seen.get("run_id") or "", "CB" if r == "CBOBJ" else "other")
        finally:
            _runs._make_run_event_callback = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
