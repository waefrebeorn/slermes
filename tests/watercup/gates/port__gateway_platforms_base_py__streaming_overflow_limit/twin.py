"""twin for gateway/platforms/base.py:streaming_overflow_limit."""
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
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "streaming_overflow_limit"
    C_FN = "streaming_overflow_limit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("BasePlatformAdapter")
        if owner_cls is None:
            return "noclass"
        sent = []
        class _Impl(owner_cls):
            @property
            def name(self):
                return "impl"
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def send(self, chat_id, content, reply_to=None, metadata=None):
                sent.append(content)
                return types.SimpleNamespace(success=True, message_id="m1", error=None)
            async def get_chat_info(self, chat_id):
                return {"name": "x", "type": "dm"}
        obj = object.__new__(_Impl)
        return str(obj.streaming_overflow_limit())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
