"""twin for gateway/platforms/api_server.py:_read_json_body."""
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
    PY_FN = "_read_json_body"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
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
        def _err(msg, status, **kw):
            seen.update(msg=msg, status=status)
            return "ERRRESP"
        saved = mod._error_response
        class _Req:
            async def json(self):
                if fx.get("json_raises"):
                    raise ValueError("bad json")
                return fx.get("body")
        try:
            mod._error_response = _err
            body, err = _aio.run(R._read_json_body(_Req()))
            if err is not None:
                return "none|%s|%d" % (seen.get("msg"), seen.get("status"))
            return "%s|none" % json.dumps(body)
        finally:
            mod._error_response = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
