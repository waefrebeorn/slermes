"""twin for gateway/relay/adapter.py:get_chat_info."""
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
    PY_FN = "get_chat_info"
    C_FN = "get_chat_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R.descriptor = types.SimpleNamespace(supports_op=lambda op: bool(fx.get("supports_op")))
        if fx.get("has_transport"):
            async def _gci(chat_id):
                return {"name": fx.get("remote_name"), "type": fx.get("remote_type")}
            R._transport = types.SimpleNamespace(get_chat_info=_gci)
        else:
            R._transport = None
        r = _asyncio.run(R.get_chat_info(fx.get("chat_id") or "c1"))
        return "%s|%s" % (r.get("name"), r.get("type"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
